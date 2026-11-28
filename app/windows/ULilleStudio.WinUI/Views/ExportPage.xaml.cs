using System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;

namespace ULilleStudio.WinUI.Views;

public sealed partial class ExportPage : Page
{
    private StudioViewModel? _vm;
    private MainWindow? _win;
    private bool _syncing;

    public ExportPage()
    {
        InitializeComponent();
    }

    protected override void OnNavigatedTo(NavigationEventArgs e)
    {
        base.OnNavigatedTo(e);
        if (e.Parameter is ValueTuple<StudioViewModel, MainWindow> tuple)
        {
            _vm = tuple.Item1;
            _win = tuple.Item2;
            _syncing = true;
            SlugBox.Text = _vm.State.Meta.Slug;
            _syncing = false;
            RefreshBanner();
        }
    }

    private void OnSlugChanged(object sender, TextChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        _vm.State.Meta.Slug = SlugBox.Text;
        _vm.CommitChanges(recompile: false);
    }

    private async void OnExportZipClick(object sender, RoutedEventArgs e)
    {
        if (_vm == null || _win == null) return;
        await _vm.ExportZipAsync(_win.WindowHandle);
        RefreshBanner();
    }

    private async void OnExportDirClick(object sender, RoutedEventArgs e)
    {
        if (_vm == null || _win == null) return;
        await _vm.ExportDirectoryAsync(_win.WindowHandle);
        RefreshBanner();
    }

    private async void OnExportPdfClick(object sender, RoutedEventArgs e)
    {
        if (_vm == null || _win == null) return;
        await _vm.ExportPdfAsync(_win.WindowHandle);
        RefreshBanner();
    }

    private void OnCopyTexClick(object sender, RoutedEventArgs e)
    {
        if (_vm == null) return;
        _vm.CopyMainTex();
        RefreshBanner();
    }

    private void OnOpenFolderClick(object sender, RoutedEventArgs e)
    {
        _vm?.OpenLastExportFolder();
    }

    private void RefreshBanner()
    {
        if (_vm == null) return;
        ResultBar.IsOpen = _vm.HasExportBanner;
        ResultBar.Message = _vm.ExportBannerMessage;
        ResultBar.Severity = _vm.ExportBannerError ? InfoBarSeverity.Error : InfoBarSeverity.Success;
        OpenFolderBtn.Visibility = string.IsNullOrEmpty(_vm.ExportBannerPath) ? Visibility.Collapsed : Visibility.Visible;
    }
}
