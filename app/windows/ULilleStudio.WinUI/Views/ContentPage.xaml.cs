using System;
using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Navigation;

namespace ULilleStudio.WinUI.Views;

public sealed partial class ContentPage : Page
{
    private StudioViewModel? _vm;

    public ContentPage()
    {
        InitializeComponent();
    }

    protected override void OnNavigatedTo(NavigationEventArgs e)
    {
        base.OnNavigatedTo(e);
        if (e.Parameter is ValueTuple<StudioViewModel, MainWindow> tuple)
        {
            _vm = tuple.Item1;
            Rebuild();
        }
    }

    private void Rebuild()
    {
        FormHost.Children.Clear();
        if (_vm == null) return;
        var st = _vm.State;

        switch (st.DocType)
        {
            case "lettre":
                BuildLettre(st);
                break;
            case "compte-rendu":
                BuildCompteRendu(st);
                break;
            case "presentation":
                BuildPresentation(st);
                break;
            default:
                BuildRapport(st);
                break;
        }
    }

    private void BuildRapport(StudioStateDto st)
    {
        AddHeading("Informations du rapport");
        AddField("Titre", st.Meta.Title, v => st.Meta.Title = v);
        AddField("Sous-titre", st.Meta.Subtitle, v => st.Meta.Subtitle = v);
        AddField("Auteur", st.Meta.Author, v => st.Meta.Author = v);
        AddField("Direction / UFR", st.Meta.Direction, v => st.Meta.Direction = v);
        AddField("Sujet PDF", st.Rapport.Subject, v => st.Rapport.Subject = v);
        AddField("Date", st.Meta.Date, v => st.Meta.Date = v);
        AddToggle("Table des matières", st.Rapport.Toc, v => st.Rapport.Toc = v);

        AddHeading($"Chapitres ({st.Rapport.Sections.Count})");
        for (int i = 0; i < st.Rapport.Sections.Count; i++)
        {
            var sec = st.Rapport.Sections[i];
            int idx = i;
            var card = CreateCard();
            AddFieldTo(card, "Titre du chapitre", sec.Title, v => sec.Title = v);
            AddAreaTo(card, "Contenu LaTeX", sec.Body, v => sec.Body = v, 96);
            if (st.Rapport.Sections.Count > 1)
            {
                var del = new Button { Content = "Supprimer ce chapitre" };
                del.Click += (_, _) => { st.Rapport.Sections.RemoveAt(idx); _vm?.CommitChanges(); Rebuild(); };
                card.Children.Add(del);
            }
            FormHost.Children.Add(WrapCard(card));
        }

        var addBtn = new Button { Content = "+ Ajouter un chapitre" };
        addBtn.Click += (_, _) =>
        {
            st.Rapport.Sections.Add(new SectionDto { Title = "Nouveau chapitre", Body = "Contenu." });
            _vm?.CommitChanges();
            Rebuild();
        };
        FormHost.Children.Add(addBtn);
    }

    private void BuildLettre(StudioStateDto st)
    {
        AddHeading("Expéditeur et destinataire");
        AddField("Direction / service", st.Lettre.Direction, v => st.Lettre.Direction = v);
        AddField("Émetteur", st.Lettre.Emitter, v => st.Lettre.Emitter = v);
        AddField("Adresse retour", st.Lettre.Address, v => st.Lettre.Address = v);
        AddArea("Destinataire", st.Lettre.Recipient, v => st.Lettre.Recipient = v, 72);
        AddField("Lieu et date", st.Lettre.LocationDate, v => st.Lettre.LocationDate = v);
        AddField("Objet", st.Lettre.Object, v => st.Lettre.Object = v);
        AddArea("Corps du courrier", st.Lettre.Body, v => st.Lettre.Body = v, 150);
        AddField("Signature", st.Lettre.Signature, v => st.Lettre.Signature = v);
    }

    private void BuildCompteRendu(StudioStateDto st)
    {
        AddHeading("Informations de la réunion");
        AddField("Intitulé", st.CompteRendu.Title, v => st.CompteRendu.Title = v);
        AddField("Date", st.CompteRendu.Date, v => st.CompteRendu.Date = v);
        AddField("Lieu", st.CompteRendu.Location, v => st.CompteRendu.Location = v);
        AddField("Secrétariat / auteur", st.Meta.Author, v => st.Meta.Author = v);
        AddToggle("Sommaire compact", st.CompteRendu.Toc, v => st.CompteRendu.Toc = v);

        AddHeading($"Participants ({st.CompteRendu.Participants.Count})");
        for (int i = 0; i < st.CompteRendu.Participants.Count; i++)
        {
            var part = st.CompteRendu.Participants[i];
            int idx = i;
            var card = CreateCard();
            AddToggleTo(card, "Présent(e)", part.Present, v => part.Present = v);
            AddFieldTo(card, "Nom", part.Name, v => part.Name = v);
            AddFieldTo(card, "Fonction", part.Role, v => part.Role = v);
            var del = new Button { Content = "Retirer" };
            del.Click += (_, _) => { st.CompteRendu.Participants.RemoveAt(idx); _vm?.CommitChanges(); Rebuild(); };
            card.Children.Add(del);
            FormHost.Children.Add(WrapCard(card));
        }

        var addPart = new Button { Content = "+ Ajouter un participant" };
        addPart.Click += (_, _) =>
        {
            st.CompteRendu.Participants.Add(new ParticipantDto { Name = "Nouvelle personne", Role = "Fonction", Present = true });
            _vm?.CommitChanges();
            Rebuild();
        };
        FormHost.Children.Add(addPart);

        AddHeading($"Ordre du jour ({st.CompteRendu.Sections.Count})");
        for (int i = 0; i < st.CompteRendu.Sections.Count; i++)
        {
            var sec = st.CompteRendu.Sections[i];
            int idx = i;
            var card = CreateCard();
            AddFieldTo(card, "Point", sec.Title, v => sec.Title = v);
            AddAreaTo(card, "Contenu", sec.Body, v => sec.Body = v, 90);
            if (st.CompteRendu.Sections.Count > 1)
            {
                var del = new Button { Content = "Supprimer" };
                del.Click += (_, _) => { st.CompteRendu.Sections.RemoveAt(idx); _vm?.CommitChanges(); Rebuild(); };
                card.Children.Add(del);
            }
            FormHost.Children.Add(WrapCard(card));
        }

        var addSec = new Button { Content = "+ Ajouter un point" };
        addSec.Click += (_, _) =>
        {
            st.CompteRendu.Sections.Add(new SectionDto { Title = "Nouveau point", Body = "Décisions." });
            _vm?.CommitChanges();
            Rebuild();
        };
        FormHost.Children.Add(addSec);
    }

    private void BuildPresentation(StudioStateDto st)
    {
        AddHeading("Page de titre");
        AddField("Titre du diaporama", st.Meta.Title, v => st.Meta.Title = v);
        AddField("Sous-titre", st.Meta.Subtitle, v => st.Meta.Subtitle = v);
        AddField("Intervenant", st.Meta.Author, v => st.Meta.Author = v);
        AddField("Faculté / direction", st.Meta.Direction, v => st.Meta.Direction = v);
        AddField("Date", st.Meta.Date, v => st.Meta.Date = v);
        AddToggle("Sommaire en début de section", st.Presentation.TocSections, v => st.Presentation.TocSections = v);

        AddHeading($"Diapositives ({st.Presentation.Slides.Count})");
        for (int i = 0; i < st.Presentation.Slides.Count; i++)
        {
            var sl = st.Presentation.Slides[i];
            int idx = i;
            var card = CreateCard();
            AddFieldTo(card, "Section", sl.Section, v => sl.Section = v);
            AddFieldTo(card, "Titre", sl.Title, v => sl.Title = v);
            AddFieldTo(card, "Sous-titre", sl.Subtitle, v => sl.Subtitle = v);
            AddAreaTo(card, "Contenu", sl.Body, v => sl.Body = v, 84);
            AddFieldTo(card, "Alerte (optionnel)", sl.AlertText, v => sl.AlertText = v);
            AddFieldTo(card, "Titre de bloc (optionnel)", sl.BlockTitle, v => sl.BlockTitle = v);
            AddFieldTo(card, "Contenu de bloc (optionnel)", sl.BlockBody, v => sl.BlockBody = v);
            if (st.Presentation.Slides.Count > 1)
            {
                var del = new Button { Content = "Supprimer" };
                del.Click += (_, _) => { st.Presentation.Slides.RemoveAt(idx); _vm?.CommitChanges(); Rebuild(); };
                card.Children.Add(del);
            }
            FormHost.Children.Add(WrapCard(card));
        }

        var addSlide = new Button { Content = "+ Ajouter une diapositive" };
        addSlide.Click += (_, _) =>
        {
            st.Presentation.Slides.Add(new SlideDto { Section = "Section", Title = "Nouvelle diapositive", Body = "- Point clé" });
            _vm?.CommitChanges();
            Rebuild();
        };
        FormHost.Children.Add(addSlide);
    }

    private void AddHeading(string title) =>
        FormHost.Children.Add(new TextBlock { Text = title, FontSize = 17, FontWeight = Microsoft.UI.Text.FontWeights.SemiBold, Margin = new Thickness(0, 6, 0, 2) });

    private void AddField(string header, string val, Action<string> setter) => AddFieldTo(FormHost, header, val, setter);
    private void AddArea(string header, string val, Action<string> setter, double height) => AddAreaTo(FormHost, header, val, setter, height);
    private void AddToggle(string header, bool val, Action<bool> setter) => AddToggleTo(FormHost, header, val, setter);

    private void AddFieldTo(StackPanel host, string header, string val, Action<string> setter)
    {
        var tb = new TextBox { Header = header, Text = val };
        tb.TextChanged += (_, _) => { setter(tb.Text); _vm?.CommitChanges(); };
        host.Children.Add(tb);
    }

    private void AddAreaTo(StackPanel host, string header, string val, Action<string> setter, double height)
    {
        var tb = new TextBox { Header = header, Text = val, AcceptsReturn = true, TextWrapping = TextWrapping.Wrap, MinHeight = height };
        tb.TextChanged += (_, _) => { setter(tb.Text); _vm?.CommitChanges(); };
        host.Children.Add(tb);
    }

    private void AddToggleTo(StackPanel host, string header, bool val, Action<bool> setter)
    {
        var ts = new ToggleSwitch { Header = header, IsOn = val };
        ts.Toggled += (_, _) => { setter(ts.IsOn); _vm?.CommitChanges(); };
        host.Children.Add(ts);
    }

    private static StackPanel CreateCard() => new() { Spacing = 8 };

    private static Border WrapCard(StackPanel inner) => new()
    {
        CornerRadius = new CornerRadius(8),
        Padding = new Thickness(12),
        BorderThickness = new Thickness(1),
        Child = inner
    };
}
