using System;
using System.ComponentModel;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using Microsoft.Win32.SafeHandles;

// Windows PowerShell 5.1 Add-Type helper. The only device target is A:.
public static class SE30Floppy {
    const int Track = 18 * 512, Size = 160 * Track;
    const uint Geometry = 0x70000, Lock = 0x90018, Dismount = 0x90020;
    const uint ReadOnly = 0x80000000, NoBuffer = 0x20000000;
    const uint ReadWrite = 0xc0000000, WriteThroughNoBuffer = 0xa0000000;
    const string Drive = @"\\.\A:";

    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern SafeFileHandle CreateFile(string name, uint access, int share, IntPtr security,
                                            int mode, uint flags, IntPtr template);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern bool DeviceIoControl(SafeFileHandle h, uint code, IntPtr input, int nInput,
                                       [Out] byte[] output, int nOutput, out int n, IntPtr overlapped);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern bool WriteFile(SafeFileHandle h, IntPtr data, int len, out int n, IntPtr ov);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern bool ReadFile(SafeFileHandle h, IntPtr data, int len, out int n, IntPtr ov);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern bool SetFilePointerEx(SafeFileHandle h, long offset, out long pos, uint origin);
    static void Check(bool ok, string action) {
        if (ok) return;
        int code = Marshal.GetLastWin32Error();
        var error = new IOException(action + " failed (" + code + "). " + new Win32Exception(code).Message);
        error.Data["Win32Error"] = code;
        throw error;
    }
    static uint BigEndian(byte[] b, int p) {
        return ((uint)b[p]<<24) | ((uint)b[p+1]<<16) | ((uint)b[p+2]<<8) | b[p+3];
    }
    public static void ValidateImage(byte[] b) {
        if (b.Length != Size || BigEndian(b, 0) != 0x4c4b6000 ||
            !Encoding.ASCII.GetString(b, 0, 1024).Contains("W68F") ||
            BigEndian(b,1028) != 0x5736384b || BigEndian(b,126*512) != 0x57365231)
            throw new InvalidDataException("Expected the Win68K internal desktop floppy.");
        uint kernel = 0, body = 0, count = BigEndian(b,126*512+4);
        if (count == 0 || count > 960) throw new InvalidDataException("Invalid RAM disk size.");
        unchecked {
            for (int i=1024; i<126*512; i+=4) kernel += BigEndian(b,i);
            for (int i=130*512; i<(130+count)*512; ++i) body = body*33 + b[i];
        }
        if (kernel != 0 || body != BigEndian(b,126*512+8))
            throw new InvalidDataException("Win68K kernel or RAM disk checksum failed.");
    }
    public static void ValidateMedia(byte[] g) {
        // DISK_GEOMETRY, F3_1Pt44_512. Reject generic removable disks.
        if (g.Length != 24 || BitConverter.ToInt64(g,0) != 80 ||
            BitConverter.ToInt32(g,8) != 2 || BitConverter.ToInt32(g,12) != 2 ||
            BitConverter.ToInt32(g,16) != 18 || BitConverter.ToInt32(g,20) != 512)
            throw new IOException("A: must report a formatted 1.44 MB 3.5-inch HD floppy.");
    }
    static void Control(SafeFileHandle h, uint code, string label) {
        int n;
        var output = new byte[code == Geometry ? 24 : 0];
        Check(DeviceIoControl(h,code,IntPtr.Zero,0,output,output.Length,out n,IntPtr.Zero), label);
        if (code == Geometry) {
            if (n != 24) throw new IOException("Incomplete floppy identification.");
            ValidateMedia(output);
        }
    }
    static void Transfer(SafeFileHandle h, byte[] image, bool write) {
        long pos;
        Check(SetFilePointerEx(h,0,out pos,0), "Seek to start");
        // Sector-aligned memory for direct, uncached volume I/O.
        IntPtr raw = Marshal.AllocHGlobal(Track + 4095);
        try {
            IntPtr buf = new IntPtr((raw.ToInt64()+4095) & ~4095L);
            byte[] readback = new byte[Track];
            string op = write ? "Writing" : "Verifying";
            for (int i=0; i<Size; i+=Track) {
                int n;
                string label = op + " sector " + i/512;
                if (i % (Track*20) == 0) Console.WriteLine("{0} {1}/160 tracks",op,i/Track);
                if (write) {
                    Marshal.Copy(image,i,buf,Track);
                    Check(WriteFile(h,buf,Track,out n,IntPtr.Zero),label);
                } else {
                    Check(ReadFile(h,buf,Track,out n,IntPtr.Zero),label);
                }
                if (n != Track) throw new IOException(label + " returned a short transfer.");
                if (!write) {
                    Marshal.Copy(buf,readback,0,Track);
                    for (int j=0; j<Track; j++)
                        if (readback[j] != image[i+j])
                            throw new IOException("Verification mismatch at sector " + (i+j)/512);
                }
            }
            Console.WriteLine("{0} 160/160 tracks",op);
        } finally { Marshal.FreeHGlobal(raw); }
    }
    // Verification never requests write access, locks or dismounts the volume.
    static void ReadBack(string path, byte[] image) {
        using (var h = CreateFile(path,ReadOnly,3,IntPtr.Zero,3,NoBuffer,IntPtr.Zero)) {
            Check(!h.IsInvalid, "Opening " + path + " for read-only verification");
            if (path == Drive) Control(h,Geometry,"Identifying A: media");
            Transfer(h,image,false);
        }
    }
    public static void VerifyA(byte[] image) {
        ValidateImage(image);
        for (int attempt=1; ; attempt++) {
            try {
                ReadBack(Drive,image);
                return;
            } catch (IOException ex) {
                // Some drives need time to become ready after the volume is closed.
                // Retry only ERROR_NOT_READY. Never retry a write or accept a partial read.
                if (!object.Equals(ex.Data["Win32Error"],21) || attempt>=4) throw;
                Console.WriteLine("A: not ready. Retrying read-only verification in 2 seconds.");
                System.Threading.Thread.Sleep(2000);
            }
        }
    }
    public static void WriteA(byte[] image) {
        ValidateImage(image);
        if (new DriveInfo("A").DriveType != DriveType.Removable)
            throw new IOException("A: is not a removable drive.");
        // Synchronous, unbuffered write-through. A separate volume-wide
        // FlushFileBuffers can fail with ERROR_NOT_READY on USB floppy drives.
        using (var h = CreateFile(Drive,ReadWrite,3,IntPtr.Zero,3,WriteThroughNoBuffer,IntPtr.Zero)) {
            Check(!h.IsInvalid, "Opening A: for raw access");
            Control(h,Geometry,"Identifying A: media");
            Control(h,Lock,"Locking A: (close Explorer windows using it)");
            Control(h,Dismount,"Dismounting A:");
            Control(h,Geometry,"Rechecking A: media");
            Transfer(h,image,true);
        } // Closing the volume handle releases its exclusive lock.
        Console.WriteLine("Write pass complete. Reopening A: read-only for comparison.");
        VerifyA(image);
    }
    // Exercise both passes on a new, disposable file without opening any device.
    public static void SelfTest(byte[] image) {
        ValidateImage(image);
        string path = Path.GetTempFileName();
        try {
            using (var h = CreateFile(path,ReadWrite,0,IntPtr.Zero,3,WriteThroughNoBuffer,IntPtr.Zero)) {
                Check(!h.IsInvalid,"Opening temporary file");
                Transfer(h,image,true);
            }
            ReadBack(path,image);
            using (var f = File.OpenWrite(path)) {
                f.Position = Size-1;
                f.WriteByte((byte)(image[Size-1]^1));
            }
            try { ReadBack(path,image); }
            catch (IOException ex) {
                if (ex.Message != "Verification mismatch at sector 2879") throw;
                Console.WriteLine("PASS detected a changed byte in the final sector.");
                return;
            }
            throw new IOException("Self-test failed to detect corrupted data.");
        } finally { File.Delete(path); }
    }
}
