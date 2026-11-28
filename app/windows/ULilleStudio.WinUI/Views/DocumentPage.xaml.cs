using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;

namespace ULilleStudio.WinUI.Views;

public sealed partial class DocumentPage : Page
{
    private StudioViewModel? _vm;
    private bool _syncing;

    public DocumentPage()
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
        var dt = _vm.State.DocType;
        DocTypeRadios.SelectedIndex = dt switch
        {
            "lettre" => 1,
            "compte-rendu" => 2,
            "presentation" => 3,
            _ => 0
        };
        LangCombo.SelectedIndex = _vm.State.Language == "en" ? 1 : 0;
        _syncing = false;
    }

    private void OnDocTypeChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        if (DocTypeRadios.SelectedItem is RadioButton rb && rb.Tag is string tag)
        {
            _vm.SetDocType(tag);
        }
    }

    private void OnLangChanged(object sender, SelectionChangedEventArgs e)
    {
        if (_syncing || _vm == null) return;
        if (LangCombo.SelectedItem is ComboBoxItem item && item.Tag is string tag)
        {
            _vm.SetLanguage(tag);
        }
    }
}
