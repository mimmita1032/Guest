// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#include "Guest/Utils/GuestEditorUtilLibrary.h"

#include "Engine/Font.h"
#include "Engine/FontFace.h"

bool UGuestEditorUtilLibrary::SetSingleFaceRuntimeFont(UFont* Font, UFontFace* Face, FName TypefaceName)
{
#if WITH_EDITOR
	if (!Font || !Face)
	{
		return false;
	}

	Font->Modify();
	Font->FontCacheType = EFontCacheType::Runtime;
	Font->LegacyFontName = TypefaceName;

	FTypeface& DefaultTypeface = Font->GetMutableInternalCompositeFont().DefaultTypeface;
	DefaultTypeface.Fonts.Reset();
	FTypefaceEntry& Entry = DefaultTypeface.Fonts.Emplace_GetRef(TypefaceName);
	Entry.Font = FFontData(Face);

	Font->MarkPackageDirty();
	Font->PostEditChange();
	return true;
#else
	return false;
#endif
}
