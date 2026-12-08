using System.ComponentModel;
using System.Runtime.CompilerServices;

namespace WinPure.App.Models;

public sealed class CacheItemModel : INotifyPropertyChanged
{
    private bool _isSelected;
    private string _sizeText = "اضغط فحص";
    private string _statusText = "جاهز";
    private ulong _scannedBytes;

    public required string Id { get; init; }
    public required string Name { get; init; }
    public required string Description { get; init; }
    public required string PathLabel { get; init; }
    public bool RequiresAdmin { get; init; }

    public bool IsSelected
    {
        get => _isSelected;
        set
        {
            if (_isSelected != value)
            {
                _isSelected = value;
                OnPropertyChanged();
            }
        }
    }

    public ulong ScannedBytes
    {
        get => _scannedBytes;
        set
        {
            if (_scannedBytes != value)
            {
                _scannedBytes = value;
                OnPropertyChanged();
            }
        }
    }

    public string SizeText
    {
        get => _sizeText;
        set
        {
            if (_sizeText != value)
            {
                _sizeText = value;
                OnPropertyChanged();
            }
        }
    }

    public string StatusText
    {
        get => _statusText;
        set
        {
            if (_statusText != value)
            {
                _statusText = value;
                OnPropertyChanged();
            }
        }
    }

    public event PropertyChangedEventHandler? PropertyChanged;

    private void OnPropertyChanged([CallerMemberName] string? name = null) =>
        PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
}
