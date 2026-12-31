#pragma once
#ifdef __MINGW32__
// MinGW defines both BYTE and boolean as unsigned char. Omit the unused
// duplicate IReference<BYTE> specialization in this translation unit.
#define ____FIReference_1_BYTE_INTERFACE_DEFINED__
#endif
#include <windows.foundation.h>
#include <windows.storage.h>
#include <winstring.h>
#ifndef __MINGW32__
#include <windows.storage.pickers.h>
#endif

namespace qotik
{
namespace detail
{
    using FileOperation  = __FIAsyncOperation_1_Windows__CStorage__CStorageFile;
    using FileCompletion = __FIAsyncOperationCompletedHandler_1_Windows__CStorage__CStorageFile;
    using Extensions     = __FIVector_1_HSTRING;
    using StorageFile    = ABI::Windows::Storage::IStorageFile;
#ifdef __MINGW32__
    // MinGW ships the collection and storage ABIs but lacks windows.storage.pickers.h.
    // Preserve the method order of the Windows.Storage.Pickers default interfaces.
    using Choices = ABI::Windows::Foundation::Collections::IMap_impl<HSTRING, Extensions*>;
    struct OpenPicker : IInspectable
    {
        virtual HRESULT STDMETHODCALLTYPE get_ViewMode(int*)                   = 0;
        virtual HRESULT STDMETHODCALLTYPE put_ViewMode(int)                    = 0;
        virtual HRESULT STDMETHODCALLTYPE get_SettingsIdentifier(HSTRING*)     = 0;
        virtual HRESULT STDMETHODCALLTYPE put_SettingsIdentifier(HSTRING)      = 0;
        virtual HRESULT STDMETHODCALLTYPE get_SuggestedStartLocation(int*)     = 0;
        virtual HRESULT STDMETHODCALLTYPE put_SuggestedStartLocation(int)      = 0;
        virtual HRESULT STDMETHODCALLTYPE get_CommitButtonText(HSTRING*)       = 0;
        virtual HRESULT STDMETHODCALLTYPE put_CommitButtonText(HSTRING)        = 0;
        virtual HRESULT STDMETHODCALLTYPE get_FileTypeFilter(Extensions**)     = 0;
        virtual HRESULT STDMETHODCALLTYPE PickSingleFileAsync(FileOperation**) = 0;
    };

    struct SavePicker : IInspectable
    {
        virtual HRESULT STDMETHODCALLTYPE get_SettingsIdentifier(HSTRING*)     = 0;
        virtual HRESULT STDMETHODCALLTYPE put_SettingsIdentifier(HSTRING)      = 0;
        virtual HRESULT STDMETHODCALLTYPE get_SuggestedStartLocation(int*)     = 0;
        virtual HRESULT STDMETHODCALLTYPE put_SuggestedStartLocation(int)      = 0;
        virtual HRESULT STDMETHODCALLTYPE get_CommitButtonText(HSTRING*)       = 0;
        virtual HRESULT STDMETHODCALLTYPE put_CommitButtonText(HSTRING)        = 0;
        virtual HRESULT STDMETHODCALLTYPE get_FileTypeChoices(Choices**)       = 0;
        virtual HRESULT STDMETHODCALLTYPE get_DefaultFileExtension(HSTRING*)   = 0;
        virtual HRESULT STDMETHODCALLTYPE put_DefaultFileExtension(HSTRING)    = 0;
        virtual HRESULT STDMETHODCALLTYPE get_SuggestedSaveFile(StorageFile**) = 0;
        virtual HRESULT STDMETHODCALLTYPE put_SuggestedSaveFile(StorageFile*)  = 0;
        virtual HRESULT STDMETHODCALLTYPE get_SuggestedFileName(HSTRING*)      = 0;
        virtual HRESULT STDMETHODCALLTYPE put_SuggestedFileName(HSTRING)       = 0;
        virtual HRESULT STDMETHODCALLTYPE PickSaveFileAsync(FileOperation**)   = 0;
    };
#else
    using OpenPicker = ABI::Windows::Storage::Pickers::IFileOpenPicker;
    using SavePicker = ABI::Windows::Storage::Pickers::IFileSavePicker;
    using Choices    = __FIMap_2_HSTRING___FIVector_1_HSTRING;
#endif
} // namespace detail
} // namespace qotik
