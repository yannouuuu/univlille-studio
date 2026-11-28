using System;
using System.ComponentModel;
using System.IO;
using System.Runtime.CompilerServices;
using System.Text;
using System.Text.Json;
using System.Threading;
using System.Threading.Tasks;
using Microsoft.UI.Dispatching;
using Microsoft.UI.Xaml.Media.Imaging;
using Windows.ApplicationModel.DataTransfer;
using Windows.Data.Pdf;
using Windows.Storage;
using Windows.Storage.Pickers;
using Windows.Storage.Streams;
using WinRT.Interop;

namespace ULilleStudio.WinUI;

public sealed class StudioViewModel : INotifyPropertyChanged, IDisposable
{
    private readonly IntPtr _handle;
    private readonly DispatcherQueue _dispatcher;
    private CancellationTokenSource? _compileCts;
    private PdfDocument? _pdfDoc;
    private string _compiledPdfPath = "";
    private string _compileLog = "";
    private string _statusText = "Aperçu gabarit";
    private bool _isCompiling;
    private bool _hasCompileError;
    private int _currentPageIndex;
    private int _pageCount;
    private double _zoomScale = 1.0;
    private BitmapImage? _renderedPageImage;
    private string _exportBannerMessage = "";
    private string _exportBannerPath = "";
    private bool _exportBannerError;

    public StudioStateDto State { get; private set; } = new();

    public event PropertyChangedEventHandler? PropertyChanged;

    public StudioViewModel(DispatcherQueue dispatcher)
    {
        _dispatcher = dispatcher;
        var assets = ResolveAssetsRoot();
        unsafe
        {
            var bytes = NativeBridge.ToUtf8Z(assets);
            fixed (byte* p = bytes)
            {
                _handle = NativeBridge.ulc_create(p);
            }
        }
        _ = NativeBridge.ulc_persist_load(_handle);
        ReloadFromC();
    }

    public void Dispose()
    {
        _compileCts?.Cancel();
        _compileCts?.Dispose();
        if (_handle != IntPtr.Zero)
        {
            _ = NativeBridge.ulc_persist_save(_handle);
            NativeBridge.ulc_destroy(_handle);
        }
    }

    private static string ResolveAssetsRoot()
    {
        var baseDir = AppContext.BaseDirectory;
        var cand = Path.Combine(baseDir, "assets");
        if (File.Exists(Path.Combine(cand, "tex", "ulille-config.sty")))
            return cand;
        var cwd = Directory.GetCurrentDirectory();
        if (File.Exists(Path.Combine(cwd, "tex", "ulille-config.sty")))
            return cwd;
        return baseDir;
    }

    public string Version => NativeBridge.PtrToUtf8(NativeBridge.ulc_version());
    public string Disclaimer => NativeBridge.PtrToUtf8(NativeBridge.ulc_disclaimer());
    public bool IsDarkMode => State.Ui.DarkMode;
    public int StepIndex => State.Ui.Step;
    public string CompileLog => _compileLog;
    public string StatusText { get => _statusText; private set { _statusText = value; Notify(); } }
    public bool IsCompiling { get => _isCompiling; private set { _isCompiling = value; Notify(); } }
    public bool HasCompileError { get => _hasCompileError; private set { _hasCompileError = value; Notify(); } }
    public int CurrentPageIndex { get => _currentPageIndex; private set { _currentPageIndex = value; Notify(); Notify(nameof(PageCounterText)); } }
    public int PageCount { get => _pageCount; private set { _pageCount = value; Notify(); Notify(nameof(PageCounterText)); Notify(nameof(HasPages)); } }
    public bool HasPages => _pageCount > 0;
    public string PageCounterText => _pageCount > 0 ? $"{_currentPageIndex + 1} / {_pageCount}" : "";
    public BitmapImage? RenderedPageImage { get => _renderedPageImage; private set { _renderedPageImage = value; Notify(); Notify(nameof(HasRenderedPage)); } }
    public bool HasRenderedPage => _renderedPageImage != null;
    public double ZoomScale { get => _zoomScale; set { _zoomScale = Math.Clamp(value, 0.5, 2.2); Notify(); Notify(nameof(PageDisplayWidth)); } }
    public double PageDisplayWidth => (State.DocType == "presentation" ? 540.0 : 420.0) * _zoomScale;
    public string ExportBannerMessage { get => _exportBannerMessage; private set { _exportBannerMessage = value; Notify(); Notify(nameof(HasExportBanner)); } }
    public string ExportBannerPath => _exportBannerPath;
    public bool ExportBannerError { get => _exportBannerError; private set { _exportBannerError = value; Notify(); } }
    public bool HasExportBanner => !string.IsNullOrEmpty(_exportBannerMessage);

    public string SuggestedSlug =>
        string.IsNullOrWhiteSpace(State.Meta.Slug) ? "document-ulille" : State.Meta.Slug.Trim();

    public void ReloadFromC()
    {
        var json = NativeBridge.TakeOwnedUtf8(NativeBridge.ulc_get_state_json(_handle));
        if (string.IsNullOrEmpty(json)) return;
        var decoded = JsonSerializer.Deserialize<StudioStateDto>(json);
        if (decoded != null)
        {
            State = decoded;
            Notify(nameof(State));
            Notify(nameof(IsDarkMode));
            Notify(nameof(StepIndex));
            Notify(nameof(SuggestedSlug));
            Notify(nameof(PageDisplayWidth));
        }
    }

    public void CommitChanges(bool recompile = true)
    {
        var json = JsonSerializer.Serialize(State);
        unsafe
        {
            var bytes = NativeBridge.ToUtf8Z(json);
            fixed (byte* p = bytes)
            {
                _ = NativeBridge.ulc_set_state_json(_handle, p);
            }
        }
        _ = NativeBridge.ulc_persist_save(_handle);
        if (recompile) ScheduleCompile();
    }

    public void SetStep(int step)
    {
        State.Ui.Step = Math.Clamp(step, 0, 3);
        CommitChanges(recompile: false);
        Notify(nameof(StepIndex));
    }

    public void ToggleDarkMode()
    {
        State.Ui.DarkMode = !State.Ui.DarkMode;
        CommitChanges(recompile: false);
        Notify(nameof(IsDarkMode));
    }

    public void SetDocType(string docType)
    {
        int idx = docType switch
        {
            "lettre" => 1,
            "compte-rendu" => 2,
            "presentation" => 3,
            _ => 0
        };
        int lang = State.Language == "en" ? 1 : 0;
        State.DocType = docType;
        NativeBridge.ulc_reset_content(_handle, idx, lang);
        ReloadFromC();
        _ = NativeBridge.ulc_persist_save(_handle);
        ScheduleCompile(immediate: true);
    }

    public void SetLanguage(string lang)
    {
        int dt = State.DocType switch
        {
            "lettre" => 1,
            "compte-rendu" => 2,
            "presentation" => 3,
            _ => 0
        };
        NativeBridge.ulc_reset_content(_handle, dt, lang == "en" ? 1 : 0);
        ReloadFromC();
        _ = NativeBridge.ulc_persist_save(_handle);
        ScheduleCompile(immediate: true);
    }

    public void ApplyPreset(string preset)
    {
        int p = preset switch
        {
            "sobre" => 1,
            "contraste" => 2,
            "personnalise" => 3,
            _ => 0
        };
        NativeBridge.ulc_apply_preset(_handle, p);
        ReloadFromC();
        _ = NativeBridge.ulc_persist_save(_handle);
        ScheduleCompile();
    }

    public void ResetCurrentContent()
    {
        SetDocType(State.DocType);
    }

    public void ScheduleCompile(bool immediate = false)
    {
        _compileCts?.Cancel();
        var cts = new CancellationTokenSource();
        _compileCts = cts;
        var token = cts.Token;

        _ = Task.Run(async () =>
        {
            if (!immediate)
            {
                try { await Task.Delay(420, token); }
                catch (OperationCanceledException) { return; }
            }
            if (token.IsCancellationRequested) return;
            await CompileNowAsync(token);
        }, token);
    }

    private async Task CompileNowAsync(CancellationToken token)
    {
        var compName = NativeBridge.PtrToUtf8(NativeBridge.ulc_detect_compiler_name(false));
        if (compName == "none")
        {
            _dispatcher.TryEnqueue(() =>
            {
                IsCompiling = false;
                HasCompileError = false;
                StatusText = "Compilateur LaTeX absent (export ZIP actif)";
            });
            return;
        }

        _dispatcher.TryEnqueue(() =>
        {
            IsCompiling = true;
            HasCompileError = false;
            StatusText = "Compilation en cours…";
        });

        string pdfPath = "";
        string summary = "";
        string log = "";
        int compilerKind = 0;
        bool ok = false;

        unsafe
        {
            var pdfBuf = new byte[4096];
            var sumBuf = new byte[256];
            fixed (byte* pPdf = pdfBuf)
            fixed (byte* pSum = sumBuf)
            {
                ok = NativeBridge.ulc_compile_pdf(
                    _handle, false,
                    pPdf, (nuint)pdfBuf.Length,
                    pSum, (nuint)sumBuf.Length,
                    out var logPtr, out compilerKind);
                pdfPath = DecodeZ(pdfBuf);
                summary = DecodeZ(sumBuf);
                log = NativeBridge.TakeOwnedUtf8(logPtr);
            }
        }

        if (token.IsCancellationRequested) return;

        if (ok && !string.IsNullOrEmpty(pdfPath) && File.Exists(pdfPath))
        {
            try
            {
                var file = await StorageFile.GetFileFromPathAsync(pdfPath);
                var doc = await PdfDocument.LoadFromFileAsync(file);
                _pdfDoc = doc;
                _compiledPdfPath = pdfPath;
                _compileLog = log;
                var cname = compilerKind == 2 ? "LuaLaTeX" : "Tectonic";

                _dispatcher.TryEnqueue(async () =>
                {
                    IsCompiling = false;
                    HasCompileError = false;
                    PageCount = (int)doc.PageCount;
                    if (CurrentPageIndex >= PageCount) CurrentPageIndex = Math.Max(0, PageCount - 1);
                    StatusText = $"Compilation réussie ({cname})";
                    await RenderCurrentPageAsync();
                });
                return;
            }
            catch (Exception ex)
            {
                summary = ex.Message;
            }
        }

        _compileLog = log;
        _dispatcher.TryEnqueue(() =>
        {
            IsCompiling = false;
            HasCompileError = true;
            StatusText = string.IsNullOrWhiteSpace(summary) ? "Erreur de compilation LaTeX" : summary;
        });
    }

    public async Task PreviousPageAsync()
    {
        if (CurrentPageIndex > 0)
        {
            CurrentPageIndex--;
            await RenderCurrentPageAsync();
        }
    }

    public async Task NextPageAsync()
    {
        if (CurrentPageIndex + 1 < PageCount)
        {
            CurrentPageIndex++;
            await RenderCurrentPageAsync();
        }
    }

    public async Task RenderCurrentPageAsync()
    {
        if (_pdfDoc == null || _pdfDoc.PageCount == 0) return;
        uint idx = (uint)Math.Clamp(CurrentPageIndex, 0, (int)_pdfDoc.PageCount - 1);
        using var page = _pdfDoc.GetPage(idx);
        using var stream = new InMemoryRandomAccessStream();
        var opts = new PdfPageRenderOptions
        {
            DestinationWidth = (uint)Math.Clamp((int)(page.Size.Width * 2.0), 900, 1800)
        };
        await page.RenderToStreamAsync(stream, opts);
        stream.Seek(0);
        var bmp = new BitmapImage();
        await bmp.SetSourceAsync(stream);
        RenderedPageImage = bmp;
    }

    public async Task ExportZipAsync(IntPtr hwnd)
    {
        var picker = new FileSavePicker();
        InitializeWithWindow.Initialize(picker, hwnd);
        picker.FileTypeChoices.Add("Archive ZIP Overleaf", new[] { ".zip" });
        picker.SuggestedFileName = SuggestedSlug;
        var file = await picker.PickSaveFileAsync();
        if (file == null) return;

        bool ok;
        unsafe
        {
            var p = NativeBridge.ToUtf8Z(file.Path);
            fixed (byte* ptr = p) ok = NativeBridge.ulc_export_zip(_handle, ptr);
        }
        _exportBannerPath = ok ? file.Path : "";
        ExportBannerError = !ok;
        ExportBannerMessage = ok ? $"Archive ZIP exportée : {file.Name}" : "Impossible d'écrire l'archive ZIP.";
    }

    public async Task ExportDirectoryAsync(IntPtr hwnd)
    {
        var picker = new FolderPicker();
        InitializeWithWindow.Initialize(picker, hwnd);
        picker.FileTypeFilter.Add("*");
        var folder = await picker.PickSingleFolderAsync();
        if (folder == null) return;

        var dst = Path.Combine(folder.Path, SuggestedSlug);
        bool ok;
        unsafe
        {
            var p = NativeBridge.ToUtf8Z(dst);
            fixed (byte* ptr = p) ok = NativeBridge.ulc_export_dir(_handle, ptr);
        }
        _exportBannerPath = ok ? dst : "";
        ExportBannerError = !ok;
        ExportBannerMessage = ok ? $"Projet LaTeX exporté dans {SuggestedSlug}\\" : "Impossible d'exporter le dossier LaTeX.";
    }

    public async Task ExportPdfAsync(IntPtr hwnd)
    {
        var picker = new FileSavePicker();
        InitializeWithWindow.Initialize(picker, hwnd);
        picker.FileTypeChoices.Add("Document PDF", new[] { ".pdf" });
        picker.SuggestedFileName = SuggestedSlug;
        var file = await picker.PickSaveFileAsync();
        if (file == null) return;

        if (string.IsNullOrEmpty(_compiledPdfPath) || !File.Exists(_compiledPdfPath))
        {
            await CompileNowAsync(CancellationToken.None);
        }
        bool ok = false;
        if (!string.IsNullOrEmpty(_compiledPdfPath) && File.Exists(_compiledPdfPath))
        {
            unsafe
            {
                var s = NativeBridge.ToUtf8Z(_compiledPdfPath);
                var d = NativeBridge.ToUtf8Z(file.Path);
                fixed (byte* ps = s) fixed (byte* pd = d) ok = NativeBridge.ulc_copy_file(ps, pd);
            }
        }
        _exportBannerPath = ok ? file.Path : "";
        ExportBannerError = !ok;
        ExportBannerMessage = ok ? $"PDF enregistré : {file.Name}" : "Compilation PDF impossible.";
    }

    public void CopyMainTex()
    {
        var tex = NativeBridge.TakeOwnedUtf8(NativeBridge.ulc_generate_main_tex(_handle));
        if (string.IsNullOrEmpty(tex)) return;
        var dp = new DataPackage();
        dp.SetText(tex);
        Clipboard.SetContent(dp);
        _exportBannerPath = "";
        ExportBannerError = false;
        ExportBannerMessage = "Code LaTeX (main.tex) copié dans le presse-papiers.";
    }

    public void OpenLastExportFolder()
    {
        if (string.IsNullOrEmpty(_exportBannerPath)) return;
        unsafe
        {
            var b = NativeBridge.ToUtf8Z(_exportBannerPath);
            fixed (byte* p = b) _ = NativeBridge.ulc_open_folder(p);
        }
    }

    private static string DecodeZ(byte[] buf)
    {
        int len = Array.IndexOf(buf, (byte)0);
        if (len < 0) len = buf.Length;
        return Encoding.UTF8.GetString(buf, 0, len);
    }

    public void Notify([CallerMemberName] string? prop = null) =>
        PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(prop));
}
