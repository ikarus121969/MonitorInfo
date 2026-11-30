using System;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Windows.Forms;

internal static class Setup
{
    private const string Title = "RainMonitorInfo Setup";

    [STAThread]
    private static void Main()
    {
        Application.EnableVisualStyles();
        try
        {
            string executable = FindRainmeter();
            if (executable == null) return;

            var version = FileVersionInfo.GetVersionInfo(executable);
            if (version.FileMajorPart < 4 ||
                (version.FileMajorPart == 4 && version.FileMinorPart < 5))
                throw new InvalidOperationException("Rainmeter 4.5 or later is required.");
            string architecture = ReadArchitecture(executable);
            string programFolder = Path.GetDirectoryName(executable);
            bool portable = File.Exists(Path.Combine(programFolder, "Rainmeter.ini"));
            string settings = portable ? programFolder : Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "Rainmeter");
            string destination = Path.Combine(settings, "Plugins", "RainMonitorInfo.dll");
            if (MessageBox.Show("Install the " + architecture + " plugin at:\n\n" + destination +
                "\n\nClose Rainmeter before continuing. Start it again after setup completes.",
                Title, MessageBoxButtons.OKCancel, MessageBoxIcon.Information) != DialogResult.OK) return;
            foreach (Process running in Process.GetProcessesByName("Rainmeter"))
            {
                using (running)
                    if (!running.HasExited)
                        throw new InvalidOperationException("Rainmeter is running. Close it and run setup again.");
            }
            Install(architecture, destination);
            MessageBox.Show("RainMonitorInfo was installed. Start Rainmeter to use the plugin.",
                Title, MessageBoxButtons.OK, MessageBoxIcon.Information);
        }
        catch (Exception error)
        {
            MessageBox.Show(error.Message, Title, MessageBoxButtons.OK, MessageBoxIcon.Error);
            Environment.ExitCode = 1;
        }
    }

    private static string FindRainmeter()
    {
        string[] candidates = {
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "Rainmeter", "Rainmeter.exe"),
            Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), "Rainmeter", "Rainmeter.exe")
        };
        using (var dialog = new OpenFileDialog())
        {
            dialog.Title = "Select the Rainmeter.exe to use with this plugin";
            dialog.Filter = "Rainmeter executable (Rainmeter.exe)|Rainmeter.exe";
            dialog.CheckFileExists = true;
            foreach (string candidate in candidates)
            {
                if (!File.Exists(candidate)) continue;
                dialog.InitialDirectory = Path.GetDirectoryName(candidate);
                dialog.FileName = Path.GetFileName(candidate);
                break;
            }
            return dialog.ShowDialog() == DialogResult.OK ? dialog.FileName : null;
        }
    }

    private static string ReadArchitecture(string file)
    {
        using (var stream = File.OpenRead(file))
        using (var reader = new BinaryReader(stream))
        {
            if (reader.ReadUInt16() != 0x5a4d)
                throw new InvalidDataException("The selected file is not a Windows executable.");
            stream.Position = 0x3c;
            stream.Position = reader.ReadInt32();
            if (reader.ReadUInt32() != 0x4550)
                throw new InvalidDataException("The selected file has an invalid PE header.");
            switch (reader.ReadUInt16())
            {
                case 0x014c: return "x86";
                case 0x8664: return "x64";
                default: throw new NotSupportedException("Setup supports only x86 and x64 Rainmeter builds.");
            }
        }
    }

    private static void Install(string architecture, string destination)
    {
        string folder = Path.GetDirectoryName(destination);
        Directory.CreateDirectory(folder);
        string staged = Path.Combine(folder, Guid.NewGuid().ToString("N") + ".tmp");
        try
        {
            using (Stream payload = Assembly.GetExecutingAssembly().GetManifestResourceStream(
                "RainMonitorInfo." + architecture + ".dll"))
            using (FileStream output = new FileStream(staged, FileMode.CreateNew, FileAccess.Write))
                payload.CopyTo(output);
            if (File.Exists(destination))
                File.Replace(staged, destination, destination + "." + Guid.NewGuid().ToString("N") + ".bak");
            else
                File.Move(staged, destination);
        }
        finally
        {
            if (File.Exists(staged)) File.Delete(staged);
        }
    }
}
