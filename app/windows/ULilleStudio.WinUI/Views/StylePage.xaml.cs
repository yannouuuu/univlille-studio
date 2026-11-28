using System;
using System.Globalization;
using Microsoft.UI;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Controls.Primitives;
using Microsoft.UI.Xaml.Media;
using Microsoft.UI.Xaml.Navigation;
using Windows.UI;

namespace ULilleStudio.WinUI.Views;

public sealed partial class StylePage : Page
{
    private StudioViewModel? _vm;
    private bool _syncing;

    private static readonly (string Name, string Hex)[] Swatches =
    {
        ("Bleu Horizon", "#000037"),
        ("Indigo Inclusif", "#5862ED"),
        ("Rouge Action", "#FC535C"),
        ("Beige Serein", "#FAF0E1"),
        ("Blanc", "#FFFFFF"),
        ("Noir", "#000000"),
        ("Surligneur", "#FFD24B"),
        ("Gris neutre", "#63656A")
    };

    public StylePage()
    {
        InitializeComponent();
    }

    protected override void OnNavigatedTo(NavigationEventArgs e)
    {
        base.OnNavigatedTo(e);
        if (e.Parameter is ValueTuple<StudioViewModel, MainWindow> tuple)
        {
            _vm = tuple.Item1;
            SyncFromModel();
        }
    }

    private void SyncFromModel()
    {
        if (_vm == null) return;
        _syncing = true;
        var st = _vm.State.Style;

        PresetCombo.SelectedIndex = st.Preset switch
        {
            "sobre" => 1,
            "contraste" => 2,
            "personnalise" => 3,
            _ => 0
        };
        BeamerThemePanel.Visibility = _vm.State.DocType == "presentation" ? Visibility.Visible : Visibility.Collapsed;
        BeamerCombo.SelectedIndex = st.BeamerTheme switch
        {
            "institutionnelClair" => 1,
            "institutionnelFonce" => 2,
            _ => 0
        };
        CoverSectionPanel.Visibility = _vm.State.DocType == "rapport" ? Visibility.Visible : Visibility.Collapsed;
        TwosideToggle.Visibility = (_vm.State.DocType is "rapport" or "compte-rendu")
            ? Visibility.Visible : Visibility.Collapsed;

        MainLogoCombo.SelectedIndex = Math.Clamp(st.LogoVariant, 0, 4);
        CoverLogoCombo.SelectedIndex = Math.Clamp(st.CoverLogoVariant, 0, 4);
        LogoHeightSlider.Value = st.LogoHeightCm;
        MainFontCombo.SelectedIndex = st.MainFont == "Marianne" ? 1 : 0;
        SansFontCombo.SelectedIndex = st.SansFont == "Spectral" ? 1 : 0;
        FontSizeBox.Value = st.FontSizePt;
        LinespreadSlider.Value = st.Linespread;
        TwosideToggle.IsOn = st.Twoside;

        RebuildColorControls();
        _syncing = false;
    }

    private void RebuildColorControls()
    {
        if (_vm == null) return;
        ColorsHost.Children.Clear();
        CoverColorsHost.Children.Clear();

        var st = _vm.State.Style;
        AddColorExpander(ColorsHost, "Fond de page", st.Fond, v => st.Fond = v);
        AddColorExpander(ColorsHost, "Texte courant", st.Texte, v => st.Texte = v);
        AddColorExpander(ColorsHost, "Structure et titres", st.Structure, v => st.Structure = v);
        AddColorExpander(ColorsHost, "Couleur d'accent", st.Accent, v => st.Accent = v);
        AddColorExpander(ColorsHost, "Surligneur", st.Surligneur, v => st.Surligneur = v);
        AddColorExpander(ColorsHost, "Liens hypertextes", st.Liens, v => st.Liens = v);

        AddColorExpander(CoverColorsHost, "Fond de couverture", st.CoverFond, v => st.CoverFond = v);
        AddColorExpander(CoverColorsHost, "Bloc bas", st.CoverBloc, v => st.CoverBloc = v);
        AddColorExpander(CoverColorsHost, "Texte couverture", st.CoverTexte, v => st.CoverTexte = v);
    }

    private void AddColorExpander(StackPanel host, string title, string initialHex, Action<string> assign)
    {
        var swatchPreview = new Border
        {
            Width = 18,
            Height = 18,
            CornerRadius = new CornerRadius(4),
            Background = new SolidColorBrush(ParseHex(initialHex)),
            BorderThickness = new Thickness(1),
            BorderBrush = new SolidColorBrush(Colors.Gray)
        };
        var hexLabel = new TextBlock
        {
            Text = initialHex.ToUpperInvariant(),
            FontFamily = new FontFamily("Consolas"),
            VerticalAlignment = VerticalAlignment.Center
        };

        var header = new StackPanel { Orientation = Orientation.Horizontal, Spacing = 10 };
        header.Children.Add(swatchPreview);
        header.Children.Add(new TextBlock { Text = title, VerticalAlignment = VerticalAlignment.Center, Width = 170 });
        header.Children.Add(hexLabel);

        var picker = new ColorPicker
        {
            Color = ParseHex(initialHex),
            IsAlphaEnabled = false,
            IsMoreButtonVisible = true
        };
        picker.ColorChanged += (_, args) =>
        {
            if (_syncing || _vm == null) return;
            var hex = FormatHex(args.NewColor);
            assign(hex);
            swatchPreview.Background = new SolidColorBrush(args.NewColor);
            hexLabel.Text = hex;
            _vm.State.Style.Preset = "personnalise";
            _vm.CommitChanges();
        };

        var swRow = new StackPanel { Orientation = Orientation.Horizontal, Spacing = 6, Margin = new Thickness(0, 0, 0, 8) };
        foreach (var sw in Swatches)
        {
            var c = ParseHex(sw.Hex);
            var btn = new Button
            {
                Width = 24,
                Height = 24,
                Padding = new Thickness(0),
                CornerRadius = new CornerRadius(12),
                Background = new SolidColorBrush(c)
            };
            ToolTipService.SetToolTip(btn, $"{sw.Name} ({sw.Hex})");
            var swHex = sw.Hex;
            btn.Click += (_, _) =>
            {
                picker.Color = ParseHex(swHex);
            };
            swRow.Children.Add(btn);
        }

        var content = new StackPanel { Spacing = 6 };
        content.Children.Add(swRow);
        content.Children.Add(picker);

        host.Children.Add(new Expander
        {
            Header = header,
            Content = content,
            HorizontalAlignment = HorizontalAlignment.Stretch,
            HorizontalContentAlignment = HorizontalAlignment.Left
        });
    }

    private void OnPresetChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        if (PresetCombo.SelectedItem is ComboBoxItem item && item.Tag is string tag)
        {
            _vm.ApplyPreset(tag);
            SyncFromModel();
        }
    }

    private void OnBeamerChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        if (BeamerCombo.SelectedItem is ComboBoxItem item && item.Tag is string tag)
        {
            _vm.State.Style.BeamerTheme = tag;
            _vm.CommitChanges();
        }
    }

    private void OnMainLogoChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        _vm.State.Style.LogoVariant = MainLogoCombo.SelectedIndex;
        _vm.CommitChanges();
    }

    private void OnCoverLogoChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        _vm.State.Style.CoverLogoVariant = CoverLogoCombo.SelectedIndex;
        _vm.CommitChanges();
    }

    private void OnLogoHeightChanged(object sender, RangeBaseValueChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        _vm.State.Style.LogoHeightCm = e.NewValue;
        _vm.CommitChanges();
    }

    private void OnMainFontChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        if (MainFontCombo.SelectedItem is ComboBoxItem item && item.Tag is string tag)
        {
            _vm.State.Style.MainFont = tag;
            _vm.CommitChanges();
        }
    }

    private void OnSansFontChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        if (SansFontCombo.SelectedItem is ComboBoxItem item && item.Tag is string tag)
        {
            _vm.State.Style.SansFont = tag;
            _vm.CommitChanges();
        }
    }

    private void OnFontSizeChanged(NumberBox sender, NumberBoxValueChangedEventArgs args)
    {
        if (_syncing || _vm == null || double.IsNaN(args.NewValue)) return;
        _vm.State.Style.FontSizePt = Math.Clamp((int)Math.Round(args.NewValue), 8, 12);
        _vm.CommitChanges();
    }

    private void OnLinespreadChanged(object sender, RangeBaseValueChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        _vm.State.Style.Linespread = e.NewValue;
        _vm.CommitChanges();
    }

    private void OnTwosideToggled(object sender, RoutedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        _vm.State.Style.Twoside = TwosideToggle.IsOn;
        _vm.CommitChanges();
    }

    private static Color ParseHex(string hex)
    {
        var s = hex.Trim().TrimStart('#');
        if (s.Length == 6 &&
            byte.TryParse(s[0..2], NumberStyles.HexNumber, CultureInfo.InvariantCulture, out var r) &&
            byte.TryParse(s[2..4], NumberStyles.HexNumber, CultureInfo.InvariantCulture, out var g) &&
            byte.TryParse(s[4..6], NumberStyles.HexNumber, CultureInfo.InvariantCulture, out var b))
        {
            return Color.FromArgb(255, r, g, b);
        }
        return Color.FromArgb(255, 0, 0, 55);
    }

    private static string FormatHex(Color c) => $"#{c.R:X2}{c.G:X2}{c.B:X2}";
}
