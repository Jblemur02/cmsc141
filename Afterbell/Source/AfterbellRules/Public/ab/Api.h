// Afterbell rules core. Engine independent: no Unreal header may be included from this folder.
// Units are Unreal's: centimetres, degrees, seconds, X forward, Y right, Z up.
#pragma once
// In an editor build Unreal sets AFTERBELLRULES_API to the word DLLEXPORT, which only its own headers define.
#if defined(_MSC_VER) && defined(AFTERBELLRULES_BUILD) && !defined(DLLEXPORT)
#define DLLEXPORT __declspec(dllexport)
#endif
#ifndef AFTERBELLRULES_API
#define AFTERBELLRULES_API
#endif
#ifdef _MSC_VER
#pragma warning(disable : 4251 4275) // standard library members inside exported classes: every module here shares one toolchain
#ifdef AFTERBELLRULES_BUILD
// Unused parameters, narrowing and shadowing are checked by the offline build with -Wall -Wextra -Wshadow -Werror.
// 4996 asks for Microsoft's own replacements of standard functions, which no other compiler has.
#pragma warning(disable : 4100 4244 4267 4305 4456 4457 4458 4459 4996)
#endif
#endif
