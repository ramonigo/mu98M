using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Net;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;
using System.Windows.Forms;

namespace MuZeus.Launcher
{
    internal static class Program
    {
        [STAThread]
        private static int Main(string[] args)
        {
            // DuckDNS is now served exclusively over HTTPS. Force TLS 1.2 so
            // older Windows/.NET defaults do not make the launcher report the
            // update server as unavailable even when the URL is reachable.
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12;

            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);

            if (args.Length >= 1 && string.Equals(args[0], "--self-test", StringComparison.OrdinalIgnoreCase))
                return RunSelfTest();

            if (args.Length >= 1 && (string.Equals(args[0], "--check-updates-only", StringComparison.OrdinalIgnoreCase) || string.Equals(args[0], "--diagnose-updates", StringComparison.OrdinalIgnoreCase)))
            {
                using (LauncherForm launcher = new LauncherForm())
                    return launcher.RunUpdateCheckOnly(string.Equals(args[0], "--diagnose-updates", StringComparison.OrdinalIgnoreCase));
            }

            if (args.Length >= 2 && string.Equals(args[0], "--render-preview", StringComparison.OrdinalIgnoreCase))
            {
                string outputPath = Path.GetFullPath(args[1]);
                try
                {
                    using (LauncherForm preview = new LauncherForm())
                    using (Bitmap bitmap = new Bitmap(preview.ClientSize.Width, preview.ClientSize.Height))
                    {
                        preview.ShowInTaskbar = false;
                        preview.StartPosition = FormStartPosition.Manual;
                        preview.Location = new Point(-32000, -32000);
                        preview.Show();
                        Application.DoEvents();
                        preview.DrawToBitmap(bitmap, preview.ClientRectangle);
                        preview.Hide();
                        bitmap.Save(outputPath, System.Drawing.Imaging.ImageFormat.Png);
                    }
                    return 0;
                }
                catch (Exception ex)
                {
                    File.WriteAllText(outputPath + ".error.txt", ex.ToString());
                    return 21;
                }
            }

            if (args.Length >= 2 && string.Equals(args[0], "--render-settings", StringComparison.OrdinalIgnoreCase))
            {
                string outputPath = Path.GetFullPath(args[1]);
                try
                {
                    using (ConfigForm preview = new ConfigForm(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Config.ini")))
                    using (Bitmap bitmap = new Bitmap(preview.ClientSize.Width, preview.ClientSize.Height))
                    {
                        preview.ShowInTaskbar = false;
                        preview.StartPosition = FormStartPosition.Manual;
                        preview.Location = new Point(-32000, -32000);
                        preview.Show();
                        Application.DoEvents();
                        preview.DrawToBitmap(bitmap, preview.ClientRectangle);
                        preview.Hide();
                        bitmap.Save(outputPath, System.Drawing.Imaging.ImageFormat.Png);
                    }
                    return 0;
                }
                catch (Exception ex)
                {
                    File.WriteAllText(outputPath + ".error.txt", ex.ToString());
                    return 22;
                }
            }

            Application.Run(new LauncherForm());
            return 0;
        }

        private static int RunSelfTest()
        {
            string temporaryIni = Path.Combine(Path.GetTempPath(), "muzeus-launcher-" + Guid.NewGuid().ToString("N") + ".ini");
            try
            {
                using (Stream resource = Assembly.GetExecutingAssembly().GetManifestResourceStream("MuZeus.Launcher.Background.png"))
                    if (resource == null || resource.Length == 0) return 10;

                IniFile.WriteString("Window", "Resolution", "6", temporaryIni);
                IniFile.WriteString("Sound", "EnableSound", "1", temporaryIni);
                if (IniFile.ReadInt("Window", "Resolution", -1, temporaryIni) != 6) return 11;
                if (IniFile.ReadInt("Sound", "EnableSound", -1, temporaryIni) != 1) return 12;
                if (!File.Exists(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "main.exe"))) return 13;
                return 0;
            }
            catch
            {
                return 20;
            }
            finally
            {
                try { if (File.Exists(temporaryIni)) File.Delete(temporaryIni); }
                catch { }
            }
        }
    }

    internal sealed class SignedUpdateEnvelope
    {
        public string payload { get; set; }
        public string signature { get; set; }
    }

    internal sealed class UpdateManifest
    {
        public int format { get; set; }
        public string version { get; set; }
        public List<UpdateFile> files { get; set; }
        public List<string> delete { get; set; }
    }

    internal sealed class UpdateFile
    {
        public string path { get; set; }
        public string sha256 { get; set; }
        public long size { get; set; }
        public string url { get; set; }
    }

    internal sealed class UpdateResult
    {
        public bool Updated { get; set; }
        public int FileCount { get; set; }
    }

    internal sealed class AppliedUpdateFile
    {
        public string Destination { get; set; }
        public string Backup { get; set; }
        public bool HadOriginal { get; set; }
    }

    internal sealed class LauncherForm : Form
    {
        private readonly string baseDirectory = AppDomain.CurrentDomain.BaseDirectory;
        private Button playButton;
        private Label updateStatus;
        private ProgressBar updateProgress;
        private bool updateRunning;

        private const string UpdatePublicKeyXml =
            "<RSAKeyValue><Modulus>sZN2ApHDjIajaU7iepj5bRqMNvtgxUcpe/UtOXk6JQSLHCRNCEOO6BeO0+Gyr2zrOBbNcF8rWrVtiYnsUo1yzCFb6alVOiZ+rfEB06GoQ3hqExfQRMByVLrykbIIcXM/oEWpLbLwZyPKovsKHT4kkTzKyWktAWjadv65bTrS2oh6UsEm1xxhamGh4dTrZ9Vks/4ZSPz5MtzYMqo8Eu2hKjLxGMm9PY4n0UBBqiWsMyUNXxW5lMQi2BQ1q8uvNH7fLrNmmjk0+ztng2G9U9Yec9a9LifcZt+k1mhEme5kxDMZUbr/zCMt7XmKmCI69Iet745dXIAyAWwFCL4Ffn/TEiz5qZhdtZwP1rh03RtBNE+maI0X2xwmrLlUHoCXHuJZjcOYnPMx6OVQsw5k1aC+P1ECGpsCT3S+IknX8ToKMuSomaF4m4Lyn8lCfBnVVnvnOyeeQmHU2Sqpm0tCug2RUFF/qJE0+xuVQuPZpcawq+TMMm5HHZJADh+iDRpA8pcl</Modulus><Exponent>AQAB</Exponent></RSAKeyValue>";

        public LauncherForm()
        {
            Text = "MuZeus Launcher";
            ClientSize = new Size(1100, 620);
            FormBorderStyle = FormBorderStyle.None;
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = Color.FromArgb(7, 10, 15);
            BackgroundImageLayout = ImageLayout.Stretch;
            DoubleBuffered = true;
            MaximizeBox = false;
            MinimumSize = new Size(900, 510);

            Stream stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("MuZeus.Launcher.Background.png");
            if (stream != null)
            {
                using (stream)
                using (Image source = Image.FromStream(stream))
                    BackgroundImage = new Bitmap(source);
            }

            Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);

            Controls.Add(CreateLogo());

            Label title = NewLabel("MU98M", 40, new Font("Georgia", 31, FontStyle.Bold), Color.FromArgb(245, 199, 77));
            title.Location = new Point(102, 28);
            title.AutoSize = true;
            Controls.Add(title);

            Label subtitle = NewLabel("O LEGADO COME\u00C7A AGORA", 14, new Font("Segoe UI", 9, FontStyle.Bold), Color.FromArgb(210, 216, 225));
            subtitle.Location = new Point(106, 80);
            subtitle.AutoSize = true;
            Controls.Add(subtitle);

            Button site = CreateButton("SITE", 790, 30, 100, 38, false);
            site.Click += delegate { OpenLink("SiteUrl"); };
            Controls.Add(site);

            Button store = CreateButton("LOJA", 898, 30, 100, 38, false);
            store.Click += delegate { OpenLink("StoreUrl"); };
            Controls.Add(store);

            Button minimize = CreateButton("_", 1007, 14, 36, 30, false);
            minimize.Font = new Font("Segoe UI", 12, FontStyle.Bold);
            minimize.Click += delegate { WindowState = FormWindowState.Minimized; };
            Controls.Add(minimize);

            Button close = CreateButton("X", 1050, 14, 36, 30, false);
            close.ForeColor = Color.FromArgb(240, 210, 210);
            close.Click += delegate { if (!updateRunning) Close(); };
            Controls.Add(close);

            Label server = NewLabel("MU ONLINE 0.98M  |  SERVIDOR MUZEUS", 24, new Font("Segoe UI", 12, FontStyle.Bold), Color.White);
            server.Location = new Point(386, 270);
            server.AutoSize = true;
            server.BackColor = Color.FromArgb(140, 8, 11, 17);
            Controls.Add(server);

            Button settings = CreateButton("CONFIGURA\u00C7\u00D5ES", 392, 430, 190, 58, false);
            settings.Click += delegate
            {
                using (ConfigForm dialog = new ConfigForm(Path.Combine(baseDirectory, "Config.ini")))
                    dialog.ShowDialog(this);
            };
            Controls.Add(settings);

            playButton = CreateButton("JOGAR", 590, 430, 190, 58, true);
            playButton.Enabled = false;
            playButton.Click += delegate { LaunchGame(); };
            Controls.Add(playButton);

            updateStatus = NewLabel(string.Empty, 22, new Font("Segoe UI", 9, FontStyle.Regular), Color.White);
            updateStatus.Location = new Point(392, 500);
            updateStatus.Size = new Size(388, 22);
            updateStatus.TextAlign = ContentAlignment.MiddleCenter;
            updateStatus.Visible = false;
            Controls.Add(updateStatus);

            updateProgress = new ProgressBar();
            updateProgress.Location = new Point(392, 526);
            updateProgress.Size = new Size(388, 8);
            updateProgress.Minimum = 0;
            updateProgress.Maximum = 100;
            updateProgress.Style = ProgressBarStyle.Continuous;
            updateProgress.Visible = false;
            Controls.Add(updateProgress);

            Label footer = NewLabel("MUZEUS  •  LAUNCHER 1.3", 20, new Font("Segoe UI", 8, FontStyle.Regular), Color.FromArgb(185, 193, 204));
            footer.Location = new Point(445, 583);
            footer.AutoSize = true;
            Controls.Add(footer);

            MouseDown += DragWindow;
            title.MouseDown += DragWindow;
            subtitle.MouseDown += DragWindow;
            FormClosing += delegate(object sender, FormClosingEventArgs e)
            {
                if (updateRunning) e.Cancel = true;
            };
            Shown += delegate { BeginUpdateCheck(); };
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            using (LinearGradientBrush top = new LinearGradientBrush(
                new Rectangle(0, 0, Width, 112), Color.FromArgb(235, 5, 8, 13), Color.FromArgb(85, 5, 8, 13), LinearGradientMode.Vertical))
                e.Graphics.FillRectangle(top, 0, 0, Width, 112);
            using (LinearGradientBrush bottom = new LinearGradientBrush(
                new Rectangle(0, Height - 200, Width, 200), Color.FromArgb(20, 5, 8, 13), Color.FromArgb(245, 5, 8, 13), LinearGradientMode.Vertical))
                e.Graphics.FillRectangle(bottom, 0, Height - 200, Width, 200);
            using (Pen border = new Pen(Color.FromArgb(170, 178, 125, 28), 2))
                e.Graphics.DrawRectangle(border, 1, 1, Width - 3, Height - 3);
        }

        private Control CreateLogo()
        {
            LogoControl logo = new LogoControl();
            logo.Location = new Point(30, 27);
            logo.Size = new Size(58, 58);
            logo.MouseDown += DragWindow;
            return logo;
        }

        private static Label NewLabel(string text, int height, Font font, Color color)
        {
            return new Label
            {
                Text = text,
                Height = height,
                Font = font,
                ForeColor = color,
                BackColor = Color.Transparent
            };
        }

        private static Button CreateButton(string text, int x, int y, int width, int height, bool primary)
        {
            Button button = new Button();
            button.Text = text;
            button.Location = new Point(x, y);
            button.Size = new Size(width, height);
            button.Cursor = Cursors.Hand;
            button.FlatStyle = FlatStyle.Flat;
            button.FlatAppearance.BorderSize = primary ? 2 : 1;
            button.FlatAppearance.BorderColor = Color.FromArgb(220, 177, 116, 18);
            button.FlatAppearance.MouseOverBackColor = primary ? Color.FromArgb(255, 218, 139, 28) : Color.FromArgb(75, 55, 25);
            button.FlatAppearance.MouseDownBackColor = Color.FromArgb(162, 100, 12);
            button.BackColor = primary ? Color.FromArgb(226, 160, 31) : Color.FromArgb(215, 9, 13, 20);
            button.ForeColor = primary ? Color.FromArgb(20, 15, 6) : Color.FromArgb(248, 210, 112);
            button.Font = new Font("Segoe UI", primary ? 16 : 9, FontStyle.Bold);
            button.UseVisualStyleBackColor = false;
            return button;
        }

        private void OpenLink(string key)
        {
            string launcherIni = Path.Combine(baseDirectory, "Launcher.ini");
            string url = IniFile.ReadString("Links", key, string.Empty, launcherIni).Trim();
            if (url.Length == 0)
            {
                MessageBox.Show(this, "O link ainda nao foi configurado no Launcher.ini.",
                    "MuZeus Launcher", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }

            try
            {
                Process.Start(new ProcessStartInfo(url) { UseShellExecute = true });
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "Nao foi possivel abrir o link.\n\n" + ex.Message,
                    "MuZeus Launcher", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void LaunchGame()
        {
            string executable = Path.Combine(baseDirectory, "main.exe");
            if (!File.Exists(executable))
            {
                MessageBox.Show(this,
                    "O arquivo main.exe nao foi encontrado.\n\nColoque o launcher dentro da mesma pasta do cliente.",
                    "MuZeus Launcher", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }

            try
            {
                ProcessStartInfo start = new ProcessStartInfo();
                start.FileName = executable;
                start.WorkingDirectory = baseDirectory;
                start.UseShellExecute = true;
                Process.Start(start);
                Close();
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "Nao foi possivel iniciar o jogo.\n\n" + ex.Message,
                    "MuZeus Launcher", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void BeginUpdateCheck()
        {
            string launcherIni = Path.Combine(baseDirectory, "Launcher.ini");
            string manifestUrl = IniFile.ReadString("Update", "ManifestUrl", string.Empty, launcherIni).Trim();
            if (manifestUrl.Length == 0)
            {
                playButton.Enabled = true;
                return;
            }

            updateRunning = true;
            updateStatus.Text = "Verificando atualizacoes...";
            updateStatus.ForeColor = Color.White;
            updateStatus.Visible = true;
            updateProgress.Value = 0;
            updateProgress.Visible = true;

            BackgroundWorker worker = new BackgroundWorker();
            worker.WorkerReportsProgress = true;
            worker.DoWork += delegate(object sender, DoWorkEventArgs e)
            {
                e.Result = CheckAndApplyUpdates(manifestUrl, (BackgroundWorker)sender);
            };
            worker.ProgressChanged += delegate(object sender, ProgressChangedEventArgs e)
            {
                updateProgress.Value = Math.Max(0, Math.Min(100, e.ProgressPercentage));
                if (e.UserState != null) updateStatus.Text = e.UserState.ToString();
            };
            worker.RunWorkerCompleted += delegate(object sender, RunWorkerCompletedEventArgs e)
            {
                updateRunning = false;
                playButton.Enabled = true;
                updateProgress.Visible = false;

                if (e.Error != null)
                {
                    LauncherFileCache.Log(baseDirectory, "failed=" + e.Error.GetType().Name);
                    updateStatus.Text = "Atualizacao indisponivel. Voce ainda pode jogar.";
                    updateStatus.ForeColor = Color.FromArgb(248, 210, 112);
                    updateStatus.Visible = true;
                    return;
                }

                UpdateResult result = (UpdateResult)e.Result;
                if (result.Updated)
                {
                    updateStatus.Text = "Atualizacao concluida: " + result.FileCount + " arquivo(s).";
                    updateStatus.ForeColor = Color.FromArgb(126, 231, 159);
                    updateStatus.Visible = true;
                }
                else
                {
                    updateStatus.Visible = false;
                }
            };
            worker.RunWorkerAsync();
        }

        internal int RunUpdateCheckOnly(bool readOnly = false)
        {
            try
            {
                string launcherIni = Path.Combine(baseDirectory, "Launcher.ini");
                string manifestUrl = IniFile.ReadString("Update", "ManifestUrl", string.Empty, launcherIni).Trim();
                if (manifestUrl.Length == 0) return 30;
                CheckAndApplyUpdates(manifestUrl, null, !readOnly);
                return 0;
            }
            catch (Exception ex)
            {
                LauncherFileCache.Log(baseDirectory, "failed=" + ex.GetType().Name);
                return 31;
            }
        }

        private UpdateResult CheckAndApplyUpdates(string manifestUrl, BackgroundWorker worker, bool applyUpdates = true)
        {
            Stopwatch elapsed = Stopwatch.StartNew();
            LauncherFileCache.Log(baseDirectory, "begin apply=" + applyUpdates);
            byte[] envelopeBytes;
            ReportUpdateProgress(worker, 0, "Consultando atualizacoes...");
            using (WebClient web = CreateWebClient())
            {
                string separator = manifestUrl.IndexOf('?') >= 0 ? "&" : "?";
                envelopeBytes = web.DownloadData(manifestUrl + separator + "t=" + DateTime.UtcNow.Ticks);
            }

            LauncherFileCache.Log(baseDirectory, "manifest_ms=" + elapsed.ElapsedMilliseconds);
            long verifyStart = elapsed.ElapsedMilliseconds;
            JavaScriptSerializer serializer = new JavaScriptSerializer();
            serializer.MaxJsonLength = 16 * 1024 * 1024;
            SignedUpdateEnvelope envelope = serializer.Deserialize<SignedUpdateEnvelope>(Encoding.UTF8.GetString(envelopeBytes));
            if (envelope == null || string.IsNullOrEmpty(envelope.payload) || string.IsNullOrEmpty(envelope.signature))
                throw new InvalidDataException("Manifesto de atualizacao invalido.");

            byte[] payload = Convert.FromBase64String(envelope.payload);
            byte[] signature = Convert.FromBase64String(envelope.signature);
            if (!VerifyManifestSignature(payload, signature))
                throw new CryptographicException("A assinatura da atualizacao nao e valida.");

            UpdateManifest manifest = serializer.Deserialize<UpdateManifest>(Encoding.UTF8.GetString(payload));
            if (manifest == null || manifest.format != 1 || manifest.files == null)
                throw new InvalidDataException("Formato de atualizacao nao suportado.");

            LauncherFileCache.Log(baseDirectory, "signature_ms=" + (elapsed.ElapsedMilliseconds - verifyStart));
            LauncherFileCache cache = new LauncherFileCache(baseDirectory);
            bool force = IniFile.ReadInt("Update", "FullVerification", 0, Path.Combine(baseDirectory, "Launcher.ini")) != 0;
            int scanned = 0, cached = 0, hashed = 0;
            long scanStart = elapsed.ElapsedMilliseconds;
            List<UpdateFile> pending = new List<UpdateFile>();
            foreach (UpdateFile item in manifest.files)
            {
                string relative = ValidateRelativePath(item.path);
                if (string.IsNullOrEmpty(item.sha256) || string.IsNullOrEmpty(item.url))
                    throw new InvalidDataException("Arquivo invalido no manifesto.");
                string destination = GetClientPath(relative);
                bool verified = false;
                if (File.Exists(destination))
                {
                    string before;
                    bool known = cache.Matches(relative, destination, item.sha256, out before);
                    if (!force && known) { verified = true; cached++; }
                    else
                    {
                        hashed++;
                        verified = string.Equals(ComputeSha256(destination), item.sha256, StringComparison.OrdinalIgnoreCase);
                        if (verified) cache.Remember(relative, destination, item.sha256, before);
                    }
                }
                if (!verified) pending.Add(item);
                scanned++;
                if (scanned % 50 == 0 || scanned == manifest.files.Count)
                    ReportUpdateProgress(worker, scanned * 20 / Math.Max(1, manifest.files.Count), "Conferindo arquivos " + scanned + " de " + manifest.files.Count + "...");
            }

            cache.Save();
            LauncherFileCache.Log(baseDirectory, "scan_ms=" + (elapsed.ElapsedMilliseconds - scanStart) + " files=" + scanned + " cached=" + cached + " hashed=" + hashed + " pending=" + pending.Count);
            List<string> deletions = new List<string>();
            foreach (string candidate in manifest.delete ?? new List<string>())
                if (File.Exists(GetClientPath(ValidateRelativePath(candidate)))) deletions.Add(candidate);
            if (!applyUpdates || (pending.Count == 0 && deletions.Count == 0))
            {
                LauncherFileCache.Log(baseDirectory, "total_ms=" + elapsed.ElapsedMilliseconds + " read_only=" + !applyUpdates);
                return new UpdateResult { Updated = false, FileCount = 0 };
            }

            string stageRoot = Path.Combine(baseDirectory, ".muzeus-update");
            string backupRoot = Path.Combine(baseDirectory, ".muzeus-backup");
            DeleteDirectoryIfPresent(stageRoot);
            DeleteDirectoryIfPresent(backupRoot);
            Directory.CreateDirectory(stageRoot);
            Directory.CreateDirectory(backupRoot);

            try
            {
                int current = 0;
                foreach (UpdateFile item in pending)
                {
                    string relative = ValidateRelativePath(item.path);
                    string staged = Path.Combine(stageRoot, relative + ".download");
                    Directory.CreateDirectory(Path.GetDirectoryName(staged));
                    Uri downloadUri = new Uri(new Uri(manifestUrl), item.url);
                    using (WebClient web = CreateWebClient())
                        web.DownloadFile(downloadUri, staged);

                    FileInfo downloaded = new FileInfo(staged);
                    if ((item.size >= 0 && downloaded.Length != item.size) ||
                        !string.Equals(ComputeSha256(staged), item.sha256, StringComparison.OrdinalIgnoreCase))
                        throw new InvalidDataException("Falha ao validar " + relative + ".");

                    current++;
                    ReportUpdateProgress(worker, 20 + (current * 60) / Math.Max(1, pending.Count),
                        "Baixando atualizacao " + current + " de " + pending.Count + "...");
                }

                List<AppliedUpdateFile> applied = new List<AppliedUpdateFile>();
                try
                {
                    current = 0;
                    foreach (UpdateFile item in pending)
                    {
                        string relative = ValidateRelativePath(item.path);
                        string staged = Path.Combine(stageRoot, relative + ".download");
                        ApplyOneFile(relative, staged, backupRoot, applied);
                        current++;
                        ReportUpdateProgress(worker, 80 + ((current * 20) / Math.Max(1, pending.Count)),
                            "Instalando atualizacao...");
                    }

                    foreach (string deletePath in deletions)
                    {
                        string relative = ValidateRelativePath(deletePath);
                        string destination = GetClientPath(relative);
                        if (!File.Exists(destination)) continue;
                        string backup = Path.Combine(backupRoot, relative);
                        Directory.CreateDirectory(Path.GetDirectoryName(backup));
                        File.Move(destination, backup);
                        applied.Add(new AppliedUpdateFile { Destination = destination, Backup = backup, HadOriginal = true });
                    }
                }
                catch
                {
                    RollBack(applied);
                    throw;
                }
            }
            finally
            {
                DeleteDirectoryIfPresent(stageRoot);
                DeleteDirectoryIfPresent(backupRoot);
            }

            LauncherFileCache.Log(baseDirectory, "total_ms=" + elapsed.ElapsedMilliseconds + " installed=" + pending.Count);
            ReportUpdateProgress(worker, 100, "Atualizacao concluida.");
            return new UpdateResult { Updated = true, FileCount = pending.Count + deletions.Count };
        }

        private static void ReportUpdateProgress(BackgroundWorker worker, int percentage, string message)
        {
            if (worker != null && worker.IsBusy)
                worker.ReportProgress(percentage, message);
        }

        private void ApplyOneFile(string relative, string staged, string backupRoot, List<AppliedUpdateFile> applied)
        {
            string destination = GetClientPath(relative);
            string backup = Path.Combine(backupRoot, relative);
            bool hadOriginal = File.Exists(destination);
            Directory.CreateDirectory(Path.GetDirectoryName(destination));
            if (hadOriginal)
            {
                Directory.CreateDirectory(Path.GetDirectoryName(backup));
                File.Move(destination, backup);
            }
            File.Move(staged, destination);
            applied.Add(new AppliedUpdateFile { Destination = destination, Backup = backup, HadOriginal = hadOriginal });
        }

        private static void RollBack(List<AppliedUpdateFile> applied)
        {
            for (int i = applied.Count - 1; i >= 0; i--)
            {
                AppliedUpdateFile item = applied[i];
                try
                {
                    if (File.Exists(item.Destination)) File.Delete(item.Destination);
                    if (item.HadOriginal && File.Exists(item.Backup))
                    {
                        Directory.CreateDirectory(Path.GetDirectoryName(item.Destination));
                        File.Move(item.Backup, item.Destination);
                    }
                }
                catch { }
            }
        }

        private string GetClientPath(string relative)
        {
            string root = Path.GetFullPath(baseDirectory).TrimEnd(Path.DirectorySeparatorChar) + Path.DirectorySeparatorChar;
            string full = Path.GetFullPath(Path.Combine(root, relative));
            if (!full.StartsWith(root, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Caminho fora da pasta do cliente.");
            return full;
        }

        private static string ValidateRelativePath(string value)
        {
            if (string.IsNullOrWhiteSpace(value)) throw new InvalidDataException("Caminho vazio no manifesto.");
            string relative = value.Replace('/', Path.DirectorySeparatorChar);
            if (Path.IsPathRooted(relative) || relative.IndexOf(':') >= 0)
                throw new InvalidDataException("Caminho absoluto no manifesto.");
            string[] parts = relative.Split(Path.DirectorySeparatorChar);
            foreach (string part in parts)
                if (part.Length == 0 || part == "." || part == "..")
                    throw new InvalidDataException("Caminho inseguro no manifesto.");
            return relative;
        }

        private static WebClient CreateWebClient()
        {
            WebClient web = new LauncherWebClient();
            if (IniFile.ReadInt("Update", "UseSystemProxy", 0, Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "Launcher.ini")) == 0) web.Proxy = null;
            web.Headers[HttpRequestHeader.UserAgent] = "MuZeus-Launcher/1.3";
            return web;
        }

        private static bool VerifyManifestSignature(byte[] payload, byte[] signature)
        {
            CspParameters parameters = new CspParameters(24);
            using (RSACryptoServiceProvider rsa = new RSACryptoServiceProvider(parameters))
            {
                rsa.PersistKeyInCsp = false;
                rsa.FromXmlString(UpdatePublicKeyXml);
                return rsa.VerifyData(payload, CryptoConfig.MapNameToOID("SHA256"), signature);
            }
        }

        private static string ComputeSha256(string path)
        {
            using (FileStream stream = File.OpenRead(path))
            using (SHA256 sha = SHA256.Create())
                return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", string.Empty).ToLowerInvariant();
        }

        private static void DeleteDirectoryIfPresent(string path)
        {
            try { if (Directory.Exists(path)) Directory.Delete(path, true); }
            catch { }
        }

        private void DragWindow(object sender, MouseEventArgs e)
        {
            if (e.Button != MouseButtons.Left) return;
            ReleaseCapture();
            SendMessage(Handle, 0xA1, new IntPtr(0x2), IntPtr.Zero);
        }

        [DllImport("user32.dll")]
        private static extern bool ReleaseCapture();

        [DllImport("user32.dll")]
        private static extern IntPtr SendMessage(IntPtr hWnd, int msg, IntPtr wParam, IntPtr lParam);
    }

    internal sealed class LogoControl : Control
    {
        public LogoControl()
        {
            SetStyle(ControlStyles.SupportsTransparentBackColor, true);
            DoubleBuffered = true;
            BackColor = Color.Transparent;
            using (Stream stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("MuZeus.Launcher.Logo.png"))
            using (Image image = Image.FromStream(stream))
                logo = new Bitmap(image);
        }

        private readonly Bitmap logo;

        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            Rectangle rect = new Rectangle(2, 2, Width - 5, Height - 5);
            e.Graphics.InterpolationMode = InterpolationMode.HighQualityBicubic;
            e.Graphics.DrawImage(logo, rect);
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) logo.Dispose();
            base.Dispose(disposing);
        }
    }

    internal sealed class ConfigForm : Form
    {
        private readonly string configPath;
        private readonly ComboBox resolution;
        private readonly CheckBox windowMode;
        private readonly CheckBox borderless;
        private readonly CheckBox soundEnabled;
        private readonly CheckBox musicEnabled;
        private readonly TrackBar soundLevel;
        private readonly TrackBar musicLevel;
        private readonly TextBox username;

        private static readonly string[] Resolutions =
        {
            "640 x 480", "800 x 600", "1024 x 768", "1280 x 1024",
            "1280 x 720", "1366 x 768", "1600 x 900", "1920 x 1080"
        };

        public ConfigForm(string configPath)
        {
            this.configPath = configPath;
            Text = "Configura\u00E7\u00F5es - MuZeus";
            ClientSize = new Size(570, 505);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = false;
            MinimizeBox = false;
            BackColor = Color.FromArgb(12, 16, 23);
            ForeColor = Color.FromArgb(235, 237, 242);
            Font = new Font("Segoe UI", 10);

            Label title = MakeLabel("CONFIGURA\u00C7\u00D5ES DO JOGO", 25, 20, 330, 34, 18, true, Color.FromArgb(240, 195, 72));
            Controls.Add(title);

            Controls.Add(MakeLabel("Resolu\u00E7\u00E3o", 25, 82, 180, 24, 10, true, ForeColor));
            resolution = new ComboBox { Left = 235, Top = 78, Width = 290, DropDownStyle = ComboBoxStyle.DropDownList };
            resolution.Items.AddRange(Resolutions);
            Controls.Add(resolution);

            windowMode = MakeCheck("Executar em modo janela", 25, 125);
            Controls.Add(windowMode);
            borderless = MakeCheck("Janela sem bordas", 300, 125);
            Controls.Add(borderless);
            windowMode.CheckedChanged += delegate { borderless.Enabled = windowMode.Checked; };

            soundEnabled = MakeCheck("Ativar efeitos sonoros", 25, 175);
            Controls.Add(soundEnabled);
            Controls.Add(MakeLabel("Volume dos efeitos", 25, 214, 180, 24, 10, false, ForeColor));
            soundLevel = MakeTrack(218, 204);
            Controls.Add(soundLevel);

            musicEnabled = MakeCheck("Ativar m\u00FAsica", 25, 265);
            Controls.Add(musicEnabled);
            Controls.Add(MakeLabel("Volume da m\u00FAsica", 25, 304, 180, 24, 10, false, ForeColor));
            musicLevel = MakeTrack(218, 294);
            Controls.Add(musicLevel);

            Controls.Add(MakeLabel("Usuario salvo", 25, 365, 180, 24, 10, true, ForeColor));
            username = new TextBox { Left = 218, Top = 360, Width = 307, BackColor = Color.FromArgb(23, 28, 37), ForeColor = Color.White, BorderStyle = BorderStyle.FixedSingle };
            Controls.Add(username);

            Label note = MakeLabel("Observacao: o modo tela cheia antigo pode nao funcionar no Windows 10/11.", 25, 405, 520, 30, 9, false, Color.FromArgb(185, 192, 203));
            Controls.Add(note);

            Button cancel = MakeDialogButton("CANCELAR", 315, 450, false);
            cancel.DialogResult = DialogResult.Cancel;
            Controls.Add(cancel);
            Button save = MakeDialogButton("SALVAR", 430, 450, true);
            save.Click += SaveSettings;
            Controls.Add(save);
            AcceptButton = save;
            CancelButton = cancel;

            LoadSettings();
        }

        private void LoadSettings()
        {
            int selected = IniFile.ReadInt("Window", "Resolution", 0, configPath);
            if (selected < 0 || selected >= Resolutions.Length) selected = 0;
            resolution.SelectedIndex = selected;
            windowMode.Checked = IniFile.ReadInt("Window", "WindowMode", 1, configPath) != 0;
            borderless.Checked = IniFile.ReadInt("Window", "Borderless", 0, configPath) != 0;
            borderless.Enabled = windowMode.Checked;
            soundEnabled.Checked = IniFile.ReadInt("Sound", "EnableSound", 1, configPath) != 0;
            musicEnabled.Checked = IniFile.ReadInt("Sound", "EnableMusic", 1, configPath) != 0;
            soundLevel.Value = Clamp(IniFile.ReadInt("Sound", "SoundLevel", 4, configPath), 0, 9);
            musicLevel.Value = Clamp(IniFile.ReadInt("Sound", "MusicLevel", 4, configPath), 0, 9);
            username.Text = IniFile.ReadString("User", "Username", string.Empty, configPath);
        }

        private void SaveSettings(object sender, EventArgs e)
        {
            try
            {
                IniFile.WriteString("Window", "Resolution", resolution.SelectedIndex.ToString(), configPath);
                IniFile.WriteString("Window", "WindowMode", windowMode.Checked ? "1" : "0", configPath);
                IniFile.WriteString("Window", "Borderless", borderless.Checked ? "1" : "0", configPath);
                IniFile.WriteString("Sound", "EnableSound", soundEnabled.Checked ? "1" : "0", configPath);
                IniFile.WriteString("Sound", "SoundLevel", soundLevel.Value.ToString(), configPath);
                IniFile.WriteString("Sound", "EnableMusic", musicEnabled.Checked ? "1" : "0", configPath);
                IniFile.WriteString("Sound", "MusicLevel", musicLevel.Value.ToString(), configPath);
                IniFile.WriteString("User", "Username", username.Text.Trim(), configPath);
                DialogResult = DialogResult.OK;
                Close();
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "Nao foi possivel salvar o Config.ini.\n\n" + ex.Message,
                    "MuZeus Launcher", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private static Label MakeLabel(string text, int x, int y, int width, int height, int size, bool bold, Color color)
        {
            return new Label
            {
                Text = text,
                Left = x,
                Top = y,
                Width = width,
                Height = height,
                ForeColor = color,
                Font = new Font("Segoe UI", size, bold ? FontStyle.Bold : FontStyle.Regular)
            };
        }

        private static CheckBox MakeCheck(string text, int x, int y)
        {
            return new CheckBox { Text = text, Left = x, Top = y, Width = 245, Height = 28, FlatStyle = FlatStyle.Flat };
        }

        private static TrackBar MakeTrack(int x, int y)
        {
            return new TrackBar { Left = x, Top = y, Width = 307, Minimum = 0, Maximum = 9, TickFrequency = 1 };
        }

        private static Button MakeDialogButton(string text, int x, int y, bool primary)
        {
            Button button = new Button
            {
                Text = text,
                Left = x,
                Top = y,
                Width = 95,
                Height = 35,
                FlatStyle = FlatStyle.Flat,
                BackColor = primary ? Color.FromArgb(218, 153, 30) : Color.FromArgb(25, 30, 39),
                ForeColor = primary ? Color.FromArgb(20, 15, 7) : Color.FromArgb(232, 202, 117),
                Font = new Font("Segoe UI", 9, FontStyle.Bold)
            };
            button.FlatAppearance.BorderColor = Color.FromArgb(205, 155, 48);
            return button;
        }

        private static int Clamp(int value, int min, int max)
        {
            return value < min ? min : (value > max ? max : value);
        }
    }

    internal static class IniFile
    {
        public static string ReadString(string section, string key, string defaultValue, string path)
        {
            StringBuilder value = new StringBuilder(2048);
            GetPrivateProfileString(section, key, defaultValue, value, value.Capacity, path);
            return value.ToString();
        }

        public static int ReadInt(string section, string key, int defaultValue, string path)
        {
            return GetPrivateProfileInt(section, key, defaultValue, path);
        }

        public static void WriteString(string section, string key, string value, string path)
        {
            if (!WritePrivateProfileString(section, key, value, path))
                throw new IOException("O Windows recusou a escrita em " + path);
        }

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode)]
        private static extern uint GetPrivateProfileString(string section, string key, string defaultValue,
            StringBuilder returnedString, int size, string filePath);

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode)]
        private static extern int GetPrivateProfileInt(string section, string key, int defaultValue, string filePath);

        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
        private static extern bool WritePrivateProfileString(string section, string key, string value, string filePath);
    }
}
