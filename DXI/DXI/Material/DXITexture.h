//Copyright, Damian Andrysiak 2025, All Rights Reserved.

#ifndef DXI_TEXTURE_H_INCLUDED
#define DXI_TEXTURE_H_INCLUDED

#include "pch.h"
#include "DXIHelpers.h"
#include "DXIMath.h"

// Simple Smart Pointer following RAII idiom, using malloc!
// No ctor for allocated memory, only raw buffers allowed
template<typename PtrType>
struct SimpleSmartPointer
{
	static_assert(std::is_trivially_copyable_v<PtrType>, "SimpleSmartPointer works only for POD like types e.g., int, float, BYTE etc.");

	DISABLE_COPY(SimpleSmartPointer)
	DISABLE_DEFAULT_CTOR(SimpleSmartPointer)

	// Ctors
	SimpleSmartPointer(const unsigned int Size)
		:	Ptr(static_cast<PtrType*>(malloc(Size)))
		,	Size(Size)
	{ }

	SimpleSmartPointer(std::nullptr_t NullPtr)
		:	Ptr(NullPtr)
		,	Size(0)
	{ }

	SimpleSmartPointer(SimpleSmartPointer&& SimpleSmartPointer)
		: Ptr(SimpleSmartPointer.Ptr)
		, Size(SimpleSmartPointer.Size)
	{
		SimpleSmartPointer.Reset();
	}

	~SimpleSmartPointer()
	{
		DeleteUnderlayingPtr();
	}

	SimpleSmartPointer& operator=(SimpleSmartPointer&& SimpleSmartPointer) noexcept
	{
		// If we want to move data from the same object, lets skip it
		if (this == &SimpleSmartPointer)
		{
			return *this;
		}

		if (Ptr)
		{
			free(Ptr);
		}

		Ptr		= std::exchange(SimpleSmartPointer.Ptr, nullptr);
		Size	= SimpleSmartPointer.Size;
		SimpleSmartPointer.Reset();
		return *this;
	}

	void Reset()
	{
		Ptr = nullptr;
		Size = 0;
	}

	PtrType* Release() 
	{
		return std::exchange(Ptr, nullptr);
	}

	_NODISCARD FORCEINLINE PtrType* const Get()
	{
		return Ptr;
	}

	_NODISCARD FORCEINLINE unsigned int GetSize() const
	{
		return Size;
	}

private:

	/* Helper function to invoke free on the underlying raw pointer */
	void DeleteUnderlayingPtr()
	{
		if (Ptr != nullptr)
		{
			free(Ptr);
			Ptr = nullptr;
		}
	}

	PtrType * Ptr;
	unsigned int Size;

};

template<typename PtrType>
SimpleSmartPointer<PtrType> MakeSimpleSmartPointer(const unsigned int Size)
{
	return SimpleSmartPointer<PtrType>(Size);
}


/**
 * Functions | Image decoding, the GPU side lives in Material
 */
int LoadImageDataFromFile(SimpleSmartPointer<BYTE>& ImageData, D3D12_RESOURCE_DESC& ResourceDescription, LPCWSTR Filename, int& BytesPerRow);

/**
 * Box filters an image down to a full mip chain, entry 0 the original, stopping at 1x1.
 * Texel size comes from the format, not always four: a grayscale png is R8_UNORM. Only
 * 8 and 16 bit channels can be averaged, anything else comes back as a single mip.
 */
_NODISCARD std::vector<std::vector<BYTE>> GenerateMipChain(const BYTE * Source, const UINT Width, const UINT Height, const UINT RowPitch, const DXGI_FORMAT Format);

/**
 * Whether GenerateMipChain can actually filter this format, rather than just copy mip 0
 */
_NODISCARD bool CanGenerateMips(const DXGI_FORMAT Format);

/**
 * Bytes a single texel occupies, which is the stride between two neighbours in a row.
 * Returns 0 for a format this does not know, rather than the -1 the bits per pixel
 * helper hands back, so callers can test it without the sign trap.
 */
_NODISCARD UINT GetFormatBytesPerTexel(const DXGI_FORMAT Format);

/**
 * How many mips an image of this size ends up with
 */
_NODISCARD UINT GetMipCount(const UINT Width, const UINT Height);

DXGI_FORMAT GetDXGIFormatFromWICFormat(WICPixelFormatGUID& WicFormatGUID);
WICPixelFormatGUID GetConvertToWICFormat(WICPixelFormatGUID& WicFormatGUID);
int GetDXGIFormatBitsPerPixel(DXGI_FORMAT& DxgiFormat);

#endif // DXI_TEXTURE_H_INCLUDED
