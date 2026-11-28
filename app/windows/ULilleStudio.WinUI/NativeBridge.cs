using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.Json.Serialization;

namespace ULilleStudio.WinUI;

internal static unsafe class NativeBridge
{
    private const string DllName = "ulille_core.dll";

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ulc_create(byte* assetsOverride);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void ulc_destroy(IntPtr handle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ulc_version();

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ulc_disclaimer();

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ulc_assets_root(IntPtr handle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ulc_detect_compiler_name([MarshalAs(UnmanagedType.I1)] bool preferLualatex);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ulc_get_state_json(IntPtr handle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool ulc_set_state_json(IntPtr handle, byte* jsonStr);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void ulc_reset_content(IntPtr handle, int docType, int lang);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void ulc_apply_preset(IntPtr handle, int presetId);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool ulc_persist_save(IntPtr handle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool ulc_persist_load(IntPtr handle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr ulc_generate_main_tex(IntPtr handle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool ulc_export_dir(IntPtr handle, byte* dstDir);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool ulc_export_zip(IntPtr handle, byte* zipPath);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool ulc_copy_file(byte* srcPath, byte* dstPath);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool ulc_compile_pdf(
        IntPtr handle,
        [MarshalAs(UnmanagedType.I1)] bool preferLualatex,
        byte* outPdfPath,
        nuint pdfCap,
        byte* outSummary,
        nuint sumCap,
        out IntPtr outLog,
        out int outCompilerKind);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool ulc_open_folder(byte* path);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void ulc_free_string(IntPtr s);

    public static byte[] ToUtf8Z(string? text)
    {
        text ??= string.Empty;
        var count = Encoding.UTF8.GetByteCount(text);
        var buf = new byte[count + 1];
        Encoding.UTF8.GetBytes(text, 0, text.Length, buf, 0);
        buf[count] = 0;
        return buf;
    }

    public static string PtrToUtf8(IntPtr ptr) =>
        ptr == IntPtr.Zero ? string.Empty : (Marshal.PtrToStringUTF8(ptr) ?? string.Empty);

    public static string TakeOwnedUtf8(IntPtr ptr)
    {
        if (ptr == IntPtr.Zero) return string.Empty;
        try
        {
            return Marshal.PtrToStringUTF8(ptr) ?? string.Empty;
        }
        finally
        {
            ulc_free_string(ptr);
        }
    }
}

public sealed class StudioStateDto
{
    [JsonPropertyName("schema_version")] public int SchemaVersion { get; set; } = 1;
    [JsonPropertyName("university_id")] public string UniversityId { get; set; } = "univ-lille";
    [JsonPropertyName("doc_type")] public string DocType { get; set; } = "rapport";
    [JsonPropertyName("language")] public string Language { get; set; } = "fr";
    [JsonPropertyName("ui")] public UiStateDto Ui { get; set; } = new();
    [JsonPropertyName("style")] public StyleDto Style { get; set; } = new();
    [JsonPropertyName("meta")] public MetaDto Meta { get; set; } = new();
    [JsonPropertyName("rapport")] public RapportDto Rapport { get; set; } = new();
    [JsonPropertyName("lettre")] public LettreDto Lettre { get; set; } = new();
    [JsonPropertyName("compte_rendu")] public CompteRenduDto CompteRendu { get; set; } = new();
    [JsonPropertyName("presentation")] public PresentationDto Presentation { get; set; } = new();
    [JsonPropertyName("validation")] public ValidationDto? Validation { get; set; }
}

public sealed class UiStateDto
{
    [JsonPropertyName("dark_mode")] public bool DarkMode { get; set; }
    [JsonPropertyName("sidebar_collapsed")] public bool SidebarCollapsed { get; set; }
    [JsonPropertyName("step")] public int Step { get; set; }
}

public sealed class StyleDto
{
    [JsonPropertyName("preset")] public string Preset { get; set; } = "institutionnel";
    [JsonPropertyName("fond")] public string Fond { get; set; } = "#FFFFFF";
    [JsonPropertyName("texte")] public string Texte { get; set; } = "#000000";
    [JsonPropertyName("structure")] public string Structure { get; set; } = "#5862ED";
    [JsonPropertyName("accent")] public string Accent { get; set; } = "#FC535C";
    [JsonPropertyName("surligneur")] public string Surligneur { get; set; } = "#FFD24B";
    [JsonPropertyName("liens")] public string Liens { get; set; } = "#000037";
    [JsonPropertyName("cover_fond")] public string CoverFond { get; set; } = "#000037";
    [JsonPropertyName("cover_bloc")] public string CoverBloc { get; set; } = "#FAF0E1";
    [JsonPropertyName("cover_texte")] public string CoverTexte { get; set; } = "#FFFFFF";
    [JsonPropertyName("logo_variant")] public int LogoVariant { get; set; }
    [JsonPropertyName("cover_logo_variant")] public int CoverLogoVariant { get; set; }
    [JsonPropertyName("logo_height_cm")] public double LogoHeightCm { get; set; } = 1.6;
    [JsonPropertyName("main_font")] public string MainFont { get; set; } = "Spectral";
    [JsonPropertyName("sans_font")] public string SansFont { get; set; } = "Marianne";
    [JsonPropertyName("font_size_pt")] public int FontSizePt { get; set; } = 11;
    [JsonPropertyName("linespread")] public double Linespread { get; set; } = 1.25;
    [JsonPropertyName("twoside")] public bool Twoside { get; set; }
    [JsonPropertyName("beamer_theme")] public string BeamerTheme { get; set; } = "projet";
}

public sealed class MetaDto
{
    [JsonPropertyName("title")] public string Title { get; set; } = "";
    [JsonPropertyName("subtitle")] public string Subtitle { get; set; } = "";
    [JsonPropertyName("author")] public string Author { get; set; } = "";
    [JsonPropertyName("direction")] public string Direction { get; set; } = "";
    [JsonPropertyName("date")] public string Date { get; set; } = "";
    [JsonPropertyName("slug")] public string Slug { get; set; } = "";
}

public sealed class SectionDto
{
    [JsonPropertyName("title")] public string Title { get; set; } = "";
    [JsonPropertyName("body")] public string Body { get; set; } = "";
}

public sealed class ParticipantDto
{
    [JsonPropertyName("name")] public string Name { get; set; } = "";
    [JsonPropertyName("role")] public string Role { get; set; } = "";
    [JsonPropertyName("present")] public bool Present { get; set; } = true;
}

public sealed class SlideDto
{
    [JsonPropertyName("section")] public string Section { get; set; } = "";
    [JsonPropertyName("title")] public string Title { get; set; } = "";
    [JsonPropertyName("subtitle")] public string Subtitle { get; set; } = "";
    [JsonPropertyName("body")] public string Body { get; set; } = "";
    [JsonPropertyName("alert_text")] public string AlertText { get; set; } = "";
    [JsonPropertyName("block_title")] public string BlockTitle { get; set; } = "";
    [JsonPropertyName("block_body")] public string BlockBody { get; set; } = "";
}

public sealed class RapportDto
{
    [JsonPropertyName("subject")] public string Subject { get; set; } = "";
    [JsonPropertyName("toc")] public bool Toc { get; set; } = true;
    [JsonPropertyName("sections")] public List<SectionDto> Sections { get; set; } = new();
}

public sealed class LettreDto
{
    [JsonPropertyName("direction")] public string Direction { get; set; } = "";
    [JsonPropertyName("emitter")] public string Emitter { get; set; } = "";
    [JsonPropertyName("address")] public string Address { get; set; } = "";
    [JsonPropertyName("recipient")] public string Recipient { get; set; } = "";
    [JsonPropertyName("location_date")] public string LocationDate { get; set; } = "";
    [JsonPropertyName("object")] public string Object { get; set; } = "";
    [JsonPropertyName("body")] public string Body { get; set; } = "";
    [JsonPropertyName("signature")] public string Signature { get; set; } = "";
}

public sealed class CompteRenduDto
{
    [JsonPropertyName("title")] public string Title { get; set; } = "";
    [JsonPropertyName("date")] public string Date { get; set; } = "";
    [JsonPropertyName("location")] public string Location { get; set; } = "";
    [JsonPropertyName("toc")] public bool Toc { get; set; } = true;
    [JsonPropertyName("participants")] public List<ParticipantDto> Participants { get; set; } = new();
    [JsonPropertyName("sections")] public List<SectionDto> Sections { get; set; } = new();
}

public sealed class PresentationDto
{
    [JsonPropertyName("toc_sections")] public bool TocSections { get; set; } = true;
    [JsonPropertyName("slides")] public List<SlideDto> Slides { get; set; } = new();
}

public sealed class ValidationErrorDto
{
    [JsonPropertyName("field")] public string Field { get; set; } = "";
    [JsonPropertyName("message")] public string Message { get; set; } = "";
}

public sealed class ValidationDto
{
    [JsonPropertyName("valid")] public bool Valid { get; set; } = true;
    [JsonPropertyName("errors")] public List<ValidationErrorDto> Errors { get; set; } = new();
}
