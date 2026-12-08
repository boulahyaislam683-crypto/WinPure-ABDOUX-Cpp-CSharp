using System;
using System.Collections.ObjectModel;
using System.Diagnostics;
using System.Linq;
using System.Threading.Tasks;
using System.Windows;
using WinPure.App.Interop;
using WinPure.App.Models;

namespace WinPure.App;

public partial class MainWindow : Window
{
    public ObservableCollection<CacheItemModel> Targets { get; } = new();
    private bool _isBusy;

    public MainWindow()
    {
        InitializeComponent();
        InitializeTargets();
        TargetsListView.ItemsSource = Targets;
        RefreshPrivilegeState();
    }

    private void InitializeTargets()
    {
        Targets.Add(new CacheItemModel
        {
            Id = "user_temp",
            Name = "ملفات المستخدم المؤقتة",
            Description = "مخلفات البرامج والتثبيت اليومية",
            PathLabel = "%LOCALAPPDATA%\\Temp",
            RequiresAdmin = false,
            IsSelected = true
        });
        Targets.Add(new CacheItemModel
        {
            Id = "windows_temp",
            Name = "ملفات ويندوز المؤقتة",
            Description = "الملفات المؤقتة للنظام في الخلفية",
            PathLabel = "C:\\Windows\\Temp",
            RequiresAdmin = true,
            IsSelected = true
        });
        Targets.Add(new CacheItemModel
        {
            Id = "browser_cache",
            Name = "كاش المتصفحات (Chrome / Edge / Brave)",
            Description = "يحذف الملفات المؤقتة فقط مع بقاء كلمات المرور",
            PathLabel = "Chrome & Edge Cache_Data",
            RequiresAdmin = false,
            IsSelected = true
        });
        Targets.Add(new CacheItemModel
        {
            Id = "apps_media_cache",
            Name = "كاش التطبيقات (Discord / Spotify / Steam)",
            Description = "تنظيف الكاش المخزن مؤقتاً لتطبيقات التواصل والوسائط",
            PathLabel = "Discord, Spotify & Steam Cache",
            RequiresAdmin = false,
            IsSelected = true
        });
        Targets.Add(new CacheItemModel
        {
            Id = "thumb_shader",
            Name = "كاش المصغرات والأيقونات و DirectX",
            Description = "إعادة بناء مصغرات Explorer والأيقونات وذاكرة Shader",
            PathLabel = "Explorer\\thumbcache, iconcache & D3DSCache",
            RequiresAdmin = false,
            IsSelected = true
        });
        Targets.Add(new CacheItemModel
        {
            Id = "dns_cache",
            Name = "ذاكرة DNS المؤقتة",
            Description = "تحديث مسارات الشبكة وحل بطء التصفح",
            PathLabel = "DnsFlushResolverCache()",
            RequiresAdmin = false,
            IsSelected = true,
            SizeText = "إجراء شبكي"
        });
        Targets.Add(new CacheItemModel
        {
            Id = "windows_update",
            Name = "كاش تحديثات ويندوز القديمة",
            Description = "إيقاف wuauserv مؤقتاً وحذف حزم التنزيل السابقة",
            PathLabel = "C:\\Windows\\SoftwareDistribution\\Download",
            RequiresAdmin = true,
            IsSelected = false
        });
        Targets.Add(new CacheItemModel
        {
            Id = "prefetch",
            Name = "ملفات Prefetch القديمة",
            Description = "تنظيف ملفات التحميل المسبق للبرامج",
            PathLabel = "C:\\Windows\\Prefetch",
            RequiresAdmin = true,
            IsSelected = false
        });
        Targets.Add(new CacheItemModel
        {
            Id = "delivery_wer",
            Name = "تقارير الأعطال وتحسين التسليم",
            Description = "حذف CrashDumps و WER و DeliveryOptimization",
            PathLabel = "WER\\ReportQueue & CrashDumps",
            RequiresAdmin = true,
            IsSelected = false
        });
        Targets.Add(new CacheItemModel
        {
            Id = "recycle_bin",
            Name = "سلة المحذوفات",
            Description = "إفراغ سلة المحذوفات على كافة الأقراص",
            PathLabel = "SHEmptyRecycleBinW()",
            RequiresAdmin = false,
            IsSelected = false,
            SizeText = "إفراغ فوري"
        });
    }

    private void RefreshPrivilegeState()
    {
        try
        {
            bool isAdmin = NativeCore.WinPure_IsAdministrator() == 1;
            PrivilegeText.Text = isAdmin ? "مسؤول النظام (مفعّل)" : "مستخدم عادي";
            AdminBtn.Visibility = isAdmin ? Visibility.Collapsed : Visibility.Visible;
        }
        catch
        {
            PrivilegeText.Text = "تعذر تحميل WinPure.Core.dll";
        }
    }

    private void SetBusy(bool busy, string status)
    {
        _isBusy = busy;
        ScanBtn.IsEnabled = !busy;
        CleanBtn.IsEnabled = !busy;
        StatusSummaryText.Text = status;
    }

    private async void ScanBtn_Click(object sender, RoutedEventArgs e)
    {
        if (_isBusy) return;
        SetBusy(true, "جاري فحص مسارات الكاش...");

        ulong totalBytes = 0;
        foreach (var item in Targets)
        {
            if (item.Id is "dns_cache" or "recycle_bin")
            {
                item.StatusText = "جاهز";
                continue;
            }

            item.StatusText = "جاري الفحص...";
            var res = await Task.Run(() =>
            {
                NativeCore.WinPure_ScanTarget(item.Id, out var scan);
                return scan;
            });

            item.ScannedBytes = res.TotalBytes;
            item.SizeText = FormatBytes(res.TotalBytes);
            item.StatusText = $"{res.FileCount} ملف";
            totalBytes += res.TotalBytes;
        }

        TotalSizeText.Text = FormatBytes(totalBytes);
        SetBusy(false, "اكتمل الفحص");
    }

    private async void CleanBtn_Click(object sender, RoutedEventArgs e)
    {
        if (_isBusy) return;
        var selected = Targets.Where(t => t.IsSelected).ToList();
        if (selected.Count == 0)
        {
            StatusSummaryText.Text = "اختر مساراً واحداً على الأقل";
            return;
        }

        SetBusy(true, "جاري تنظيف الكاش...");
        ulong totalFreed = 0;
        uint totalDeleted = 0;

        bool autoClose = AutoCloseAppsCheck.IsChecked == true;
        foreach (var item in selected)
        {
            item.StatusText = autoClose ? "إغلاق التطبيقات وتنظيف..." : "جاري التنظيف...";
            var result = await Task.Run(() =>
            {
                uint closed = 0;
                if (autoClose)
                {
                    NativeCore.WinPure_CloseAppsForTarget(item.Id, out closed);
                }
                NativeCore.WinPure_CleanTarget(item.Id, out var clean);
                return (clean, closed);
            });

            var res = result.clean;
            uint closedApps = result.closed;
            totalFreed += res.FreedBytes;
            totalDeleted += res.DeletedFiles;

            if (item.Id is "dns_cache" or "recycle_bin")
            {
                item.StatusText = res.StatusCode == 0 ? "تم التنفيذ" : "تعذر التنفيذ";
            }
            else
            {
                item.ScannedBytes = 0;
                item.SizeText = "0 م.ب";
                if (closedApps > 0)
                {
                    item.StatusText = $"أُغلق {closedApps} تطبيق · نظيف ({res.DeletedFiles} ملف)";
                }
                else
                {
                    item.StatusText = res.SkippedFiles > 0
                        ? $"حُذف {res.DeletedFiles} (تخطي {res.SkippedFiles} قيد الاستخدام)"
                        : $"تم تنظيف {res.DeletedFiles} ملف";
                }
            }
        }

        TotalSizeText.Text = FormatBytes(totalFreed);
        SetBusy(false, $"تم تحرير {FormatBytes(totalFreed)} ({totalDeleted} ملف)");
    }

    private void AdminBtn_Click(object sender, RoutedEventArgs e)
    {
        try
        {
            var exePath = Environment.ProcessPath;
            if (string.IsNullOrEmpty(exePath)) return;

            Process.Start(new ProcessStartInfo(exePath)
            {
                UseShellExecute = true,
                Verb = "runas"
            });
            Application.Current.Shutdown();
        }
        catch
        {
            StatusSummaryText.Text = "تم إلغاء طلب صلاحيات المسؤول";
        }
    }

    private void SelectAll_Click(object sender, RoutedEventArgs e)
    {
        foreach (var item in Targets) item.IsSelected = true;
    }

    private void ClearAll_Click(object sender, RoutedEventArgs e)
    {
        foreach (var item in Targets) item.IsSelected = false;
    }

    private static string FormatBytes(ulong bytes)
    {
        if (bytes < 1024) return $"{bytes} ب";
        double kb = bytes / 1024.0;
        if (kb < 1024) return $"{kb:0.0} ك.ب";
        double mb = kb / 1024.0;
        if (mb < 1024) return $"{mb:0.0} م.ب";
        double gb = mb / 1024.0;
        return $"{gb:0.00} ج.ب";
    }
}
