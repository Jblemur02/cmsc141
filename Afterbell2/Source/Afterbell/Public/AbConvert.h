#pragma once
#include "CoreMinimal.h"
#include "ab/Kit.h"
#include <string>
#include <string_view>

// Exported, because the editor module logs here too.
AFTERBELL_API DECLARE_LOG_CATEGORY_EXTERN(LogAfterbell, Log, All);

/** The rules use the same units and axes as the engine, so these only change types. */
namespace AbTo
{
	inline FVector Vec(const ab::Vec3& V) { return FVector(V.x, V.y, V.z); }
	inline FRotator Rot(const ab::Rot& R) { return FRotator(R.pitch, R.yaw, R.roll); }
	inline FQuat Quat(const ab::Mat3& M) { return FMatrix(Vec(M.x), Vec(M.y), Vec(M.z), FVector::ZeroVector).ToQuat(); }
	inline FString Str(std::string_view S)
	{
		const FUTF8ToTCHAR Wide(S.data(), static_cast<int32>(S.size()));
		return FString::ConstructFromPtrSize(Wide.Get(), Wide.Length());
	}
	inline FName Name(std::string_view S) { return FName(*Str(S)); }
}
namespace AbFrom
{
	inline ab::Vec3 Vec(const FVector& V) { return ab::Vec3(static_cast<float>(V.X), static_cast<float>(V.Y), static_cast<float>(V.Z)); }
	inline std::string Str(const FString& S)
	{
		const FTCHARToUTF8 Narrow(*S);
		return std::string(Narrow.Get(), static_cast<size_t>(Narrow.Length()));
	}
}
