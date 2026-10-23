// Copyright (c) 2026 Anything Left Behind?. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GuestEditorUtilLibrary.generated.h"

class UFont;
class UFontFace;

/**
 * UGuestEditorUtilLibrary
 *
 * 에디터에서만 쓰는 자동화 보조 함수 모음. 파이썬/MCP 스크립트에서 호출한다.
 * 런타임 빌드에서는 전부 아무것도 하지 않고 false를 돌려준다.
 */
UCLASS()
class GUEST_API UGuestEditorUtilLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * 폰트 페이스 하나를 기본 타입페이스로 갖는 런타임 합성 폰트를 구성한다.
	 * UMG의 폰트 슬롯은 UFont만 받으므로, TTF를 임포트해 생긴 UFontFace를 감싸는 용도.
	 * @param Font          비어 있는(또는 덮어쓸) Font 에셋
	 * @param Face          임포트된 FontFace 에셋
	 * @param TypefaceName  타입페이스 이름 (보통 "Regular")
	 * @return 성공 여부. 에디터가 아니면 false.
	 */
	UFUNCTION(BlueprintCallable, Category = "Guest|Editor|Font")
	static bool SetSingleFaceRuntimeFont(UFont* Font, UFontFace* Face, FName TypefaceName = TEXT("Regular"));
};
