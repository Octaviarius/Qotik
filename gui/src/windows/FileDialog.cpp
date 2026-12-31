#include "Picker.h"
#include "WindowState.h"

#include <qotik/core/Application.h>
#include <qotik/gui/FileDialog.h>
#include <roapi.h>
#include <shobjidl.h>

namespace qotik
{
namespace
{
    using namespace detail;

    struct String
    {
        HSTRING value = nullptr;
        ~String()
        {
            WindowsDeleteString(value);
        }

        bool set(const std::wstring& text)
        {
            return SUCCEEDED(WindowsCreateString(text.c_str(), UINT32(text.size()), &value));
        }
    };

    const IID openPickerId = {
        0x2ca8278a,
        0x12c5,
        0x4c5f,
        {0x89, 0x77, 0x94, 0x54, 0x77, 0x93, 0xc2, 0x41}
    };

    const IID savePickerId = {
        0x3286ffcb,
        0x617f,
        0x4cc5,
        {0xaf, 0x6a, 0xb3, 0xfd, 0xf2, 0x9a, 0xd1, 0x45}
    };

    template <class Picker>
    bool create(HWND parent, const wchar_t* name, REFIID id, ComPtr<Picker>& picker)
    {
        String                        type;
        ComPtr<IInspectable>          object;
        ComPtr<IInitializeWithWindow> init;
        if (!type.set(name) || FAILED(RoActivateInstance(type.value, &object)) || FAILED(object.As(&init))
            || FAILED(init->Initialize(parent)))
        {
            return false;
        }

        return SUCCEEDED(object->QueryInterface(id, reinterpret_cast<void**>(picker.GetAddressOf())));
    }

    struct Completion final : FileCompletion
    {
        EventLoop::Handle         loop = detail::application().eventLoop().handle();
        EventLoop::Task           done;
        LONG                      refs = 1;
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) override
        {
            if (!out)
            {
                return E_POINTER;
            }
            *out = nullptr;
            if (id != __uuidof(IUnknown) && id != __uuidof(FileCompletion))
            {
                return E_NOINTERFACE;
            }
            *out = static_cast<FileCompletion*>(this);
            AddRef();
            return S_OK;
        }

        ULONG STDMETHODCALLTYPE AddRef() override
        {
            return InterlockedIncrement(&refs);
        }

        ULONG STDMETHODCALLTYPE Release() override
        {
            auto n = InterlockedDecrement(&refs);
            if (!n)
            {
                delete this;
            }

            return n;
        }

        HRESULT STDMETHODCALLTYPE Invoke(FileOperation*, AsyncStatus) override
        {
            try
            {
                loop.post(done);
                return S_OK;
            }
            catch (...)
            {
                return E_FAIL;
            }
        }
    };
} // namespace

struct FileDialog::Private
{
    HRESULT               initialized = RoInitialize(RO_INIT_SINGLETHREADED);
    ComPtr<FileOperation> operation;
    ~Private()
    {
        if (operation)
        {
            ComPtr<IAsyncInfo> info;
            if (SUCCEEDED(operation.As(&info)))
            {
                info->Cancel();
            }

            operation.Reset();
        }

        if (SUCCEEDED(initialized))
        {
            RoUninitialize();
        }
    }

    std::string result()
    {
        ComPtr<StorageFile>                         file;
        ComPtr<ABI::Windows::Storage::IStorageItem> item;
        String                                      path;
        if (FAILED(operation->GetResults(&file)) || !file || FAILED(file.As(&item))
            || FAILED(item->get_Path(&path.value)))
        {
            return {};
        }

        UINT32      length = 0;
        const auto* data   = WindowsGetStringRawBuffer(path.value, &length);
        const int   size   = WideCharToMultiByte(CP_UTF8, 0, data, int(length), nullptr, 0, nullptr, nullptr);
        std::string text(size, '\0');
        if (size)
        {
            WideCharToMultiByte(CP_UTF8, 0, data, int(length), &text[0], size, nullptr, nullptr);
        }

        return text;
    }
};

FileDialog::FileDialog()  = default;
FileDialog::~FileDialog() = default;

bool FileDialog::open(Window& parent, Mode mode, const std::string& extension)
{
    if (d || !parent.isVisible() || parent.isBlocked()
        || (!extension.empty()
            && (extension.size() < 2 || extension.front() != '.'
                || extension.find_first_of("\\/*?") != std::string::npos)))
    {
        return false;
    }

    auto request = std::make_shared<Private>();
    if (FAILED(request->initialized))
    {
        return false;
    }

    String             suffix;
    ComPtr<OpenPicker> picker;
    ComPtr<Extensions> filter;
    const auto         ext = extension.empty() ? (mode == Mode::Open ? L"*" : L".txt") : detail::wide(extension);
    if (!suffix.set(ext) || !create(parent.d->handle, L"Windows.Storage.Pickers.FileOpenPicker", openPickerId, picker)
        || FAILED(picker->get_FileTypeFilter(&filter)) || FAILED(filter->Append(suffix.value)))
    {
        return false;
    }

    if (mode == Mode::Open)
    {
        if (FAILED(picker->PickSingleFileAsync(&request->operation)))
        {
            return false;
        }
    }
    else
    {
        ComPtr<SavePicker> save;
        ComPtr<Choices>    choices;
        boolean            replaced = false;
        if (!create(parent.d->handle, L"Windows.Storage.Pickers.FileSavePicker", savePickerId, save)
            || FAILED(save->get_FileTypeChoices(&choices))
            || FAILED(choices->Insert(suffix.value, filter.Get(), &replaced))
            || FAILED(save->PickSaveFileAsync(&request->operation)))
        {
            return false;
        }
    }

    ComPtr<Completion> callback;
    callback.Attach(new Completion);
    std::weak_ptr<Private> token = request;
    callback->done               = [this, token] {
        if (auto pending = token.lock())
        {
            auto path = pending->result();
            pending->operation.Reset();
            d.reset();
            finished(path);
        }
    };

    if (FAILED(request->operation->put_Completed(callback.Get())))
    {
        return false;
    }

    d = request;
    return true;
}
} // namespace qotik
