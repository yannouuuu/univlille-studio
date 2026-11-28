using System;
using System.ComponentModel;
using Microsoft.UI;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Input;
using Microsoft.UI.Xaml.Media;
using ULilleStudio.WinUI.Views;
using Windows.Graphics;
using WinRT.Interop;

namespace ULilleStudio.WinUI;

public sealed partial class MainWindow : Window
{
    public StudioViewModel ViewModel { get; }
    private bool _updatingNav;

    public MainWindow()
    {
        InitializeComponent();
        ExtendsContentIntoTitleBar = true;
        SetTitleBar(AppTitleBar);
        AppWindow.Resize(new SizeInt32(1280, 820));

        ViewModel = new StudioViewModel(DispatcherQueue);
        ViewModel.PropertyChanged += OnViewModelPropertyChanged;
        Closed += (_, _) => ViewModel.Dispose();

        NavView.SelectedItem = NavView.MenuItems[ViewModel.StepIndex];
        NavigateToStep(ViewModel.StepIndex);
        SyncWindowState();
        ViewModel.ScheduleCompile(immediate: true);
    }

    public IntPtr WindowHandle => WindowNative.GetWindowHandle(this);

    private void OnViewModelPropertyChanged(object? sender, PropertyChangedEventArgs e)
    {
        SyncWindowState();
    }

    private void SyncWindowState()
    {
        RootGrid.RequestedTheme = ViewModel.IsDarkMode ? ElementTheme.Dark : ElementTheme.Light;

        int step = ViewModel.StepIndex;
        PrevStepBtn.Visibility = step > 0 ? Visibility.Visible : Visibility.Collapsed;
        ResetBtn.Visibility = step == 0 ? Visibility.Visible : Visibility.Collapsed;
        NextStepLabel.Text = step < 3 ? "Continuer" : "Exporter ZIP";

        CompileRing.IsActive = ViewModel.IsCompiling;
        CompileRing.Visibility = ViewModel.IsCompiling ? Visibility.Visible : Visibility.Collapsed;
        StatusDot.Visibility = ViewModel.IsCompiling ? Visibility.Collapsed : Visibility.Visible;
        StatusDot.Fill = new SolidColorBrush(ViewModel.HasCompileError ? Colors.OrangeRed : Colors.LimeGreen);
        StatusLabel.Text = ViewModel.StatusText;

        bool hasPages = ViewModel.HasPages && ViewModel.HasRenderedPage;
        PdfSheetFrame.Visibility = hasPages ? Visibility.Visible : Visibility.Collapsed;
        PlaceholderSheet.Visibility = hasPages ? Visibility.Collapsed : Visibility.Visible;
        PageCounterLabel.Text = ViewModel.HasPages ? ViewModel.PageCounterText : "—";

        if (hasPages)
        {
            PdfImage.Source = ViewModel.RenderedPageImage;
            PdfImage.Width = ViewModel.PageDisplayWidth;
        }
        else
        {
            PlaceholderDocLabel.Text = ViewModel.State.DocType;
            PlaceholderTitle.Text = string.IsNullOrWhiteSpace(ViewModel.State.Meta.Title)
                ? "Document Université de Lille" : ViewModel.State.Meta.Title;
            PlaceholderAuthor.Text = ViewModel.State.Meta.Author;
        }

        _updatingNav = true;
        if (step >= 0 && step < NavView.MenuItems.Count)
        {
            NavView.SelectedItem = NavView.MenuItems[step];
        }
        _updatingNav = false;
    }

    private void NavigateToStep(int step)
    {
        Type target = step switch
        {
            1 => typeof(StylePage),
            2 => typeof(ContentPage),
            3 => typeof(ExportPage),
            _ => typeof(DocumentPage)
        };
        ContentFrame.Navigate(target, (ViewModel, this));
    }

    private void OnNavSelectionChanged(NavigationView sender, NavigationViewSelectionChangedEventArgs args)
    {
        if (_updatingNav) return;
        if (args.SelectedItemContainer is NavigationViewItem item &&
            item.Tag is string tagStr &&
            int.TryParse(tagStr, out int idx))
        {
            ViewModel.SetStep(idx);
            NavigateToStep(idx);
        }
    }

    private void OnPrevStep(object sender, RoutedEventArgs e)
    {
        int prev = Math.Max(0, ViewModel.StepIndex - 1);
        ViewModel.SetStep(prev);
        NavigateToStep(prev);
    }

    private void OnResetClick(object sender, RoutedEventArgs e)
    {
        ViewModel.ResetCurrentContent();
        NavigateToStep(ViewModel.StepIndex);
    }

    private async void OnNextOrExportClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel.StepIndex < 3)
        {
            int next = ViewModel.StepIndex + 1;
            ViewModel.SetStep(next);
            NavigateToStep(next);
        }
        else
        {
            await ViewModel.ExportZipAsync(WindowHandle);
        }
    }

    private void OnThemeTapped(object sender, TappedRoutedEventArgs e) => ViewModel.ToggleDarkMode();

    private async void OnAboutTapped(object sender, TappedRoutedEventArgs e)
    {
        var dialog = new ContentDialog
        {
            Title = $"ULille Studio {ViewModel.Version}",
            Content = $"{ViewModel.Disclaimer}.\n\nStyles LaTeX originaux par Pierre Boulet (GPL v3). Interface native WinUI 3 reliée à ulille_core.dll.",
            CloseButtonText = "Fermer",
            XamlRoot = RootGrid.XamlRoot
        };
        await dialog.ShowAsync();
    }

    private async void OnShowLogClick(object sender, RoutedEventArgs e)
    {
        var box = new TextBox
        {
            Text = string.IsNullOrWhiteSpace(ViewModel.CompileLog) ? "Aucun journal disponible." : ViewModel.CompileLog,
            IsReadOnly = true,
            AcceptsReturn = true,
            TextWrapping = TextWrapping.Wrap,
            Height = 320,
            FontFamily = new FontFamily("Consolas")
        };
        var dialog = new ContentDialog
        {
            Title = "Journal de compilation LaTeX",
            Content = box,
            CloseButtonText = "Fermer",
            XamlRoot = RootGrid.XamlRoot
        };
        await dialog.ShowAsync();
    }

    private async void OnPrevPage(object sender, RoutedEventArgs e) => await ViewModel.PreviousPageAsync();
    private async void OnNextPage(object sender, RoutedEventArgs e) => await ViewModel.NextPageAsync();
    private void OnZoomOut(object sender, RoutedEventArgs e) => ViewModel.ZoomScale -= 0.15;
    private void OnZoomIn(object sender, RoutedEventArgs e) => ViewModel.ZoomScale += 0.15;
    private void OnRecompileClick(object sender, RoutedEventArgs e) => ViewModel.ScheduleCompile(immediate: true);
}
