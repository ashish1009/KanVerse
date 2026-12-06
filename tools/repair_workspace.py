#!/usr/bin/env python3
"""
Regenerates clean Xcode project definitions (KanVerse_Core.xcodeproj and
KanVerse_Kreator.xcodeproj) and KanVerse.xcworkspace/contents.xcworkspacedata
without loose folder references.
"""

from pathlib import Path


CORE_PBXPROJ = """// !$*UTF8*$!
{
\tarchiveVersion = 1;
\tclasses = {
\t};
\tobjectVersion = 56;
\tobjects = {

/* Begin PBXBuildFile section */
\t\tA10000010000000000000001 /* Version.hpp in Headers */ = {isa = PBXBuildFile; fileRef = A20000010000000000000001 /* Version.hpp */; };
\t\tA10000020000000000000001 /* Window.hpp in Headers */ = {isa = PBXBuildFile; fileRef = A20000020000000000000001 /* Window.hpp */; };
\t\tA10000030000000000000001 /* MacWindow.hpp in Headers */ = {isa = PBXBuildFile; fileRef = A20000030000000000000001 /* MacWindow.hpp */; };
\t\tA10000040000000000000001 /* Version.cpp in Sources */ = {isa = PBXBuildFile; fileRef = A20000040000000000000001 /* Version.cpp */; };
\t\tA10000050000000000000001 /* MacWindow.mm in Sources */ = {isa = PBXBuildFile; fileRef = A20000050000000000000001 /* MacWindow.mm */; };
/* End PBXBuildFile section */

/* Begin PBXFileReference section */
\t\tA20000010000000000000001 /* Version.hpp */ = {isa = PBXFileReference; lastKnownFileType = sourcecode.cpp.h; path = Version.hpp; sourceTree = "<group>"; };
\t\tA20000020000000000000001 /* Window.hpp */ = {isa = PBXFileReference; lastKnownFileType = sourcecode.cpp.h; path = Window.hpp; sourceTree = "<group>"; };
\t\tA20000030000000000000001 /* MacWindow.hpp */ = {isa = PBXFileReference; lastKnownFileType = sourcecode.cpp.h; path = MacWindow.hpp; sourceTree = "<group>"; };
\t\tA20000040000000000000001 /* Version.cpp */ = {isa = PBXFileReference; lastKnownFileType = sourcecode.cpp.cpp; path = Version.cpp; sourceTree = "<group>"; };
\t\tA20000050000000000000001 /* MacWindow.mm */ = {isa = PBXFileReference; lastKnownFileType = sourcecode.cpp.objcpp; path = MacWindow.mm; sourceTree = "<group>"; };
\t\tA20000060000000000000001 /* libKanVerse_Core.a */ = {isa = PBXFileReference; explicitFileType = archive.ar; includeInIndex = 0; path = libKanVerse_Core.a; sourceTree = BUILT_PRODUCTS_DIR; };
/* End PBXFileReference section */

/* Begin PBXFrameworksBuildPhase section */
\t\tA30000010000000000000001 /* Frameworks */ = {
\t\t\tisa = PBXFrameworksBuildPhase;
\t\t\tbuildActionMask = 2147483647;
\t\t\tfiles = (
\t\t\t);
\t\t\trunOnlyForDeploymentPostprocessing = 0;
\t\t};
/* End PBXFrameworksBuildPhase section */

/* Begin PBXGroup section */
\t\tA40000010000000000000001 = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA40000020000000000000001 /* Include */,
\t\t\t\tA40000070000000000000001 /* Source */,
\t\t\t\tA400000A0000000000000001 /* Products */,
\t\t\t);
\t\t\tsourceTree = "<group>";
\t\t};
\t\tA40000020000000000000001 /* Include */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA40000030000000000000001 /* KanVerse */,
\t\t\t);
\t\t\tpath = Include;
\t\t\tsourceTree = "<group>";
\t\t};
\t\tA40000030000000000000001 /* KanVerse */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA40000040000000000000001 /* Core */,
\t\t\t\tA40000050000000000000001 /* Platform */,
\t\t\t);
\t\t\tpath = KanVerse;
\t\t\tsourceTree = "<group>";
\t\t};
\t\tA40000040000000000000001 /* Core */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA20000010000000000000001 /* Version.hpp */,
\t\t\t);
\t\t\tpath = Core;
\t\t\tsourceTree = "<group>";
\t\t};
\t\tA40000050000000000000001 /* Platform */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA20000020000000000000001 /* Window.hpp */,
\t\t\t\tA40000060000000000000001 /* Mac */,
\t\t\t);
\t\t\tpath = Platform;
\t\t\tsourceTree = "<group>";
\t\t};
\t\tA40000060000000000000001 /* Mac */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA20000030000000000000001 /* MacWindow.hpp */,
\t\t\t);
\t\t\tpath = Mac;
\t\t\tsourceTree = "<group>";
\t\t};
\t\tA40000070000000000000001 /* Source */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA40000080000000000000001 /* Core */,
\t\t\t\tA40000090000000000000001 /* Platform */,
\t\t\t);
\t\t\tpath = Source;
\t\t\tsourceTree = "<group>";
\t\t};
\t\tA40000080000000000000001 /* Core */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA20000040000000000000001 /* Version.cpp */,
\t\t\t);
\t\t\tpath = Core;
\t\t\tsourceTree = "<group>";
\t\t};
\t\tA40000090000000000000001 /* Platform */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA400000B0000000000000001 /* Mac */,
\t\t\t);
\t\t\tpath = Platform;
\t\t\tsourceTree = "<group>";
\t\t};
\t\tA400000B0000000000000001 /* Mac */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA20000050000000000000001 /* MacWindow.mm */,
\t\t\t);
\t\t\tpath = Mac;
\t\t\tsourceTree = "<group>";
\t\t};
\t\tA400000A0000000000000001 /* Products */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tA20000060000000000000001 /* libKanVerse_Core.a */,
\t\t\t);
\t\t\tname = Products;
\t\t\tsourceTree = "<group>";
\t\t};
/* End PBXGroup section */

/* Begin PBXHeadersBuildPhase section */
\t\tA50000010000000000000001 /* Headers */ = {
\t\t\tisa = PBXHeadersBuildPhase;
\t\t\tbuildActionMask = 2147483647;
\t\t\tfiles = (
\t\t\t\tA10000010000000000000001 /* Version.hpp in Headers */,
\t\t\t\tA10000020000000000000001 /* Window.hpp in Headers */,
\t\t\t\tA10000030000000000000001 /* MacWindow.hpp in Headers */,
\t\t\t);
\t\t\trunOnlyForDeploymentPostprocessing = 0;
\t\t};
/* End PBXHeadersBuildPhase section */

/* Begin PBXNativeTarget section */
\t\tA60000010000000000000001 /* KanVerse_Core */ = {
\t\t\tisa = PBXNativeTarget;
\t\t\tbuildConfigurationList = A80000020000000000000001 /* Build configuration list for PBXNativeTarget "KanVerse_Core" */;
\t\t\tbuildPhases = (
\t\t\t\tA50000010000000000000001 /* Headers */,
\t\t\t\tA70000010000000000000001 /* Sources */,
\t\t\t\tA30000010000000000000001 /* Frameworks */,
\t\t\t);
\t\t\tbuildRules = (
\t\t\t);
\t\t\tdependencies = (
\t\t\t);
\t\t\tname = KanVerse_Core;
\t\t\tproductName = KanVerse_Core;
\t\t\tproductReference = A20000060000000000000001 /* libKanVerse_Core.a */;
\t\t\tproductType = "com.apple.product-type.library.static";
\t\t};
/* End PBXNativeTarget section */

/* Begin PBXProject section */
\t\tA90000010000000000000001 /* Project object */ = {
\t\t\tisa = PBXProject;
\t\t\tattributes = {
\t\t\t\tBuildIndependentTargetsInParallel = 1;
\t\t\t\tLastUpgradeCheck = 1600;
\t\t\t\tTargetAttributes = {
\t\t\t\t\tA60000010000000000000001 = {
\t\t\t\t\t\tCreatedOnToolsVersion = 16.0;
\t\t\t\t\t};
\t\t\t\t};
\t\t\t};
\t\t\tbuildConfigurationList = A80000010000000000000001 /* Build configuration list for PBXProject "KanVerse_Core" */;
\t\t\tcompatibilityVersion = "Xcode 14.0";
\t\t\tdevelopmentRegion = en;
\t\t\thasScannedForEncodings = 0;
\t\t\tknownRegions = (
\t\t\t\ten,
\t\t\t\tBase,
\t\t\t);
\t\t\tmainGroup = A40000010000000000000001;
\t\t\tproductRefGroup = A400000A0000000000000001 /* Products */;
\t\t\tprojectDirPath = "";
\t\t\tprojectRoot = "";
\t\t\ttargets = (
\t\t\t\tA60000010000000000000001 /* KanVerse_Core */,
\t\t\t);
\t\t};
/* End PBXProject section */

/* Begin PBXSourcesBuildPhase section */
\t\tA70000010000000000000001 /* Sources */ = {
\t\t\tisa = PBXSourcesBuildPhase;
\t\t\tbuildActionMask = 2147483647;
\t\t\tfiles = (
\t\t\t\tA10000040000000000000001 /* Version.cpp in Sources */,
\t\t\t\tA10000050000000000000001 /* MacWindow.mm in Sources */,
\t\t\t);
\t\t\trunOnlyForDeploymentPostprocessing = 0;
\t\t};
/* End PBXSourcesBuildPhase section */

/* Begin XCBuildConfiguration section */
\t\tAA0000010000000000000001 /* Debug */ = {
\t\t\tisa = XCBuildConfiguration;
\t\t\tbuildSettings = {
\t\t\t\tALWAYS_SEARCH_USER_PATHS = NO;
\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = "c++23";
\t\t\t\tCLANG_CXX_LIBRARY = "libc++";
\t\t\t\tCLANG_ENABLE_MODULES = YES;
\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;
\t\t\t\tCLANG_WARN_BOOL_CONVERSION = YES;
\t\t\t\tCLANG_WARN_CONSTANT_CONVERSION = YES;
\t\t\t\tCLANG_WARN_EMPTY_BODY = YES;
\t\t\t\tCLANG_WARN_ENUM_CONVERSION = YES;
\t\t\t\tCLANG_WARN_INT_CONVERSION = YES;
\t\t\t\tCLANG_WARN_UNREACHABLE_CODE = YES;
\t\t\t\tCOPY_PHASE_STRIP = NO;
\t\t\t\tDEBUG_INFORMATION_FORMAT = dwarf;
\t\t\t\tENABLE_STRICT_OBJC_MSGSEND = YES;
\t\t\t\tENABLE_TESTABILITY = YES;
\t\t\t\tGCC_NO_COMMON_BLOCKS = YES;
\t\t\t\tGCC_OPTIMIZATION_LEVEL = 0;
\t\t\t\tGCC_PREPROCESSOR_DEFINITIONS = (
\t\t\t\t\t"DEBUG=1",
\t\t\t\t\t"$(inherited)",
\t\t\t\t);
\t\t\t\tGCC_WARN_ABOUT_RETURN_TYPE = YES_ERROR;
\t\t\t\tGCC_WARN_UNINITIALIZED_AUTOS = YES_AGGRESSIVE;
\t\t\t\tGCC_WARN_UNUSED_FUNCTION = YES;
\t\t\t\tGCC_WARN_UNUSED_VARIABLE = YES;
\t\t\t\tMACOSX_DEPLOYMENT_TARGET = 14.0;
\t\t\t\tONLY_ACTIVE_ARCH = YES;
\t\t\t\tSDKROOT = macosx;
\t\t\t};
\t\t\tname = Debug;
\t\t};
\t\tAA0000020000000000000001 /* Release */ = {
\t\t\tisa = XCBuildConfiguration;
\t\t\tbuildSettings = {
\t\t\t\tALWAYS_SEARCH_USER_PATHS = NO;
\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = "c++23";
\t\t\t\tCLANG_CXX_LIBRARY = "libc++";
\t\t\t\tCLANG_ENABLE_MODULES = YES;
\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;
\t\t\t\tCLANG_WARN_BOOL_CONVERSION = YES;
\t\t\t\tCLANG_WARN_CONSTANT_CONVERSION = YES;
\t\t\t\tCLANG_WARN_EMPTY_BODY = YES;
\t\t\t\tCLANG_WARN_ENUM_CONVERSION = YES;
\t\t\t\tCLANG_WARN_INT_CONVERSION = YES;
\t\t\t\tCLANG_WARN_UNREACHABLE_CODE = YES;
\t\t\t\tCOPY_PHASE_STRIP = NO;
\t\t\t\tDEBUG_INFORMATION_FORMAT = "dwarf-with-dsym";
\t\t\t\tENABLE_NS_ASSERTIONS = NO;
\t\t\t\tENABLE_STRICT_OBJC_MSGSEND = YES;
\t\t\t\tGCC_NO_COMMON_BLOCKS = YES;
\t\t\t\tGCC_WARN_ABOUT_RETURN_TYPE = YES_ERROR;
\t\t\t\tGCC_WARN_UNINITIALIZED_AUTOS = YES_AGGRESSIVE;
\t\t\t\tGCC_WARN_UNUSED_FUNCTION = YES;
\t\t\t\tGCC_WARN_UNUSED_VARIABLE = YES;
\t\t\t\tMACOSX_DEPLOYMENT_TARGET = 14.0;
\t\t\t\tSDKROOT = macosx;
\t\t\t};
\t\t\tname = Release;
\t\t};
\t\tAA0000030000000000000001 /* Debug */ = {
\t\t\tisa = XCBuildConfiguration;
\t\t\tbuildSettings = {
\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = "c++23";
\t\t\t\tCLANG_CXX_LIBRARY = "libc++";
\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;
\t\t\t\tEXECUTABLE_PREFIX = lib;
\t\t\t\tHEADER_SEARCH_PATHS = "$(SRCROOT)/Include";
\t\t\t\tPRODUCT_NAME = "$(TARGET_NAME)";
\t\t\t\tSKIP_INSTALL = YES;
\t\t\t};
\t\t\tname = Debug;
\t\t};
\t\tAA0000040000000000000001 /* Release */ = {
\t\t\tisa = XCBuildConfiguration;
\t\t\tbuildSettings = {
\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = "c++23";
\t\t\t\tCLANG_CXX_LIBRARY = "libc++";
\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;
\t\t\t\tEXECUTABLE_PREFIX = lib;
\t\t\t\tHEADER_SEARCH_PATHS = "$(SRCROOT)/Include";
\t\t\t\tPRODUCT_NAME = "$(TARGET_NAME)";
\t\t\t\tSKIP_INSTALL = YES;
\t\t\t};
\t\t\tname = Release;
\t\t};
/* End XCBuildConfiguration section */

/* Begin XCConfigurationList section */
\t\tA80000010000000000000001 /* Build configuration list for PBXProject "KanVerse_Core" */ = {
\t\t\tisa = XCConfigurationList;
\t\t\tbuildConfigurations = (
\t\t\t\tAA0000010000000000000001 /* Debug */,
\t\t\t\tAA0000020000000000000001 /* Release */,
\t\t\t);
\t\t\tdefaultConfigurationIsVisible = 0;
\t\t\tdefaultConfigurationName = Release;
\t\t};
\t\tA80000020000000000000001 /* Build configuration list for PBXNativeTarget "KanVerse_Core" */ = {
\t\t\tisa = XCConfigurationList;
\t\t\tbuildConfigurations = (
\t\t\t\tAA0000030000000000000001 /* Debug */,
\t\t\t\tAA0000040000000000000001 /* Release */,
\t\t\t);
\t\t\tdefaultConfigurationIsVisible = 0;
\t\t\tdefaultConfigurationName = Release;
\t\t};
/* End XCConfigurationList section */

\t};
\trootObject = A90000010000000000000001 /* Project object */;
}
"""

KREATOR_PBXPROJ = """// !$*UTF8*$!
{
\tarchiveVersion = 1;
\tclasses = {
\t};
\tobjectVersion = 56;
\tobjects = {

/* Begin PBXBuildFile section */
\t\tB10000010000000000000001 /* Main.mm in Sources */ = {isa = PBXBuildFile; fileRef = B20000010000000000000001 /* Main.mm */; };
/* End PBXBuildFile section */

/* Begin PBXCopyFilesBuildPhase section */
\t\tB50000010000000000000001 /* CopyFiles */ = {
\t\t\tisa = PBXCopyFilesBuildPhase;
\t\t\tbuildActionMask = 2147483647;
\t\t\tdstPath = /usr/share/man/man1/;
\t\t\tdstSubfolderSpec = 0;
\t\t\tfiles = (
\t\t\t);
\t\t\trunOnlyForDeploymentPostprocessing = 1;
\t\t};
/* End PBXCopyFilesBuildPhase section */

/* Begin PBXFileReference section */
\t\tB20000010000000000000001 /* Main.mm */ = {isa = PBXFileReference; lastKnownFileType = sourcecode.cpp.objcpp; path = Main.mm; sourceTree = "<group>"; };
\t\tB20000020000000000000001 /* KanVerse_Kreator */ = {isa = PBXFileReference; explicitFileType = "compiled.mach-o.executable"; includeInIndex = 0; path = KanVerse_Kreator; sourceTree = BUILT_PRODUCTS_DIR; };
/* End PBXFileReference section */

/* Begin PBXFrameworksBuildPhase section */
\t\tB30000010000000000000001 /* Frameworks */ = {
\t\t\tisa = PBXFrameworksBuildPhase;
\t\t\tbuildActionMask = 2147483647;
\t\t\tfiles = (
\t\t\t);
\t\t\trunOnlyForDeploymentPostprocessing = 0;
\t\t};
/* End PBXFrameworksBuildPhase section */

/* Begin PBXGroup section */
\t\tB40000010000000000000001 = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tB40000020000000000000001 /* Source */,
\t\t\t\tB40000030000000000000001 /* Products */,
\t\t\t);
\t\t\tsourceTree = "<group>";
\t\t};
\t\tB40000020000000000000001 /* Source */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tB20000010000000000000001 /* Main.mm */,
\t\t\t);
\t\t\tpath = Source;
\t\t\tsourceTree = "<group>";
\t\t};
\t\tB40000030000000000000001 /* Products */ = {
\t\t\tisa = PBXGroup;
\t\t\tchildren = (
\t\t\t\tB20000020000000000000001 /* KanVerse_Kreator */,
\t\t\t);
\t\t\tname = Products;
\t\t\tsourceTree = "<group>";
\t\t};
/* End PBXGroup section */

/* Begin PBXNativeTarget section */
\t\tB60000010000000000000001 /* KanVerse_Kreator */ = {
\t\t\tisa = PBXNativeTarget;
\t\t\tbuildConfigurationList = B80000020000000000000001 /* Build configuration list for PBXNativeTarget "KanVerse_Kreator" */;
\t\t\tbuildPhases = (
\t\t\t\tB70000010000000000000001 /* Sources */,
\t\t\t\tB30000010000000000000001 /* Frameworks */,
\t\t\t\tB50000010000000000000001 /* CopyFiles */,
\t\t\t);
\t\t\tbuildRules = (
\t\t\t);
\t\t\tdependencies = (
\t\t\t);
\t\t\tname = KanVerse_Kreator;
\t\t\tproductName = KanVerse_Kreator;
\t\t\tproductReference = B20000020000000000000001 /* KanVerse_Kreator */;
\t\t\tproductType = "com.apple.product-type.tool";
\t\t};
/* End PBXNativeTarget section */

/* Begin PBXProject section */
\t\tB90000010000000000000001 /* Project object */ = {
\t\t\tisa = PBXProject;
\t\t\tattributes = {
\t\t\t\tBuildIndependentTargetsInParallel = 1;
\t\t\t\tLastUpgradeCheck = 1600;
\t\t\t\tTargetAttributes = {
\t\t\t\t\tB60000010000000000000001 = {
\t\t\t\t\t\tCreatedOnToolsVersion = 16.0;
\t\t\t\t\t};
\t\t\t\t};
\t\t\t};
\t\t\tbuildConfigurationList = B80000010000000000000001 /* Build configuration list for PBXProject "KanVerse_Kreator" */;
\t\t\tcompatibilityVersion = "Xcode 14.0";
\t\t\tdevelopmentRegion = en;
\t\t\thasScannedForEncodings = 0;
\t\t\tknownRegions = (
\t\t\t\ten,
\t\t\t\tBase,
\t\t\t);
\t\t\tmainGroup = B40000010000000000000001;
\t\t\tproductRefGroup = B40000030000000000000001 /* Products */;
\t\t\tprojectDirPath = "";
\t\t\tprojectRoot = "";
\t\t\ttargets = (
\t\t\t\tB60000010000000000000001 /* KanVerse_Kreator */,
\t\t\t);
\t\t};
/* End PBXProject section */

/* Begin PBXSourcesBuildPhase section */
\t\tB70000010000000000000001 /* Sources */ = {
\t\t\tisa = PBXSourcesBuildPhase;
\t\t\tbuildActionMask = 2147483647;
\t\t\tfiles = (
\t\t\t\tB10000010000000000000001 /* Main.mm in Sources */,
\t\t\t);
\t\t\trunOnlyForDeploymentPostprocessing = 0;
\t\t};
/* End PBXSourcesBuildPhase section */

/* Begin XCBuildConfiguration section */
\t\tBA0000010000000000000001 /* Debug */ = {
\t\t\tisa = XCBuildConfiguration;
\t\t\tbuildSettings = {
\t\t\t\tALWAYS_SEARCH_USER_PATHS = NO;
\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = "c++23";
\t\t\t\tCLANG_CXX_LIBRARY = "libc++";
\t\t\t\tCLANG_ENABLE_MODULES = YES;
\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;
\t\t\t\tCLANG_WARN_BOOL_CONVERSION = YES;
\t\t\t\tCLANG_WARN_CONSTANT_CONVERSION = YES;
\t\t\t\tCLANG_WARN_EMPTY_BODY = YES;
\t\t\t\tCLANG_WARN_ENUM_CONVERSION = YES;
\t\t\t\tCLANG_WARN_INT_CONVERSION = YES;
\t\t\t\tCLANG_WARN_UNREACHABLE_CODE = YES;
\t\t\t\tCOPY_PHASE_STRIP = NO;
\t\t\t\tDEBUG_INFORMATION_FORMAT = dwarf;
\t\t\t\tENABLE_STRICT_OBJC_MSGSEND = YES;
\t\t\t\tENABLE_TESTABILITY = YES;
\t\t\t\tGCC_NO_COMMON_BLOCKS = YES;
\t\t\t\tGCC_OPTIMIZATION_LEVEL = 0;
\t\t\t\tGCC_PREPROCESSOR_DEFINITIONS = (
\t\t\t\t\t"DEBUG=1",
\t\t\t\t\t"$(inherited)",
\t\t\t\t);
\t\t\t\tGCC_WARN_ABOUT_RETURN_TYPE = YES_ERROR;
\t\t\t\tGCC_WARN_UNINITIALIZED_AUTOS = YES_AGGRESSIVE;
\t\t\t\tGCC_WARN_UNUSED_FUNCTION = YES;
\t\t\t\tGCC_WARN_UNUSED_VARIABLE = YES;
\t\t\t\tMACOSX_DEPLOYMENT_TARGET = 14.0;
\t\t\t\tONLY_ACTIVE_ARCH = YES;
\t\t\t\tSDKROOT = macosx;
\t\t\t};
\t\t\tname = Debug;
\t\t};
\t\tBA0000020000000000000001 /* Release */ = {
\t\t\tisa = XCBuildConfiguration;
\t\t\tbuildSettings = {
\t\t\t\tALWAYS_SEARCH_USER_PATHS = NO;
\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = "c++23";
\t\t\t\tCLANG_CXX_LIBRARY = "libc++";
\t\t\t\tCLANG_ENABLE_MODULES = YES;
\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;
\t\t\t\tCLANG_WARN_BOOL_CONVERSION = YES;
\t\t\t\tCLANG_WARN_CONSTANT_CONVERSION = YES;
\t\t\t\tCLANG_WARN_EMPTY_BODY = YES;
\t\t\t\tCLANG_WARN_ENUM_CONVERSION = YES;
\t\t\t\tCLANG_WARN_INT_CONVERSION = YES;
\t\t\t\tCLANG_WARN_UNREACHABLE_CODE = YES;
\t\t\t\tCOPY_PHASE_STRIP = NO;
\t\t\t\tDEBUG_INFORMATION_FORMAT = "dwarf-with-dsym";
\t\t\t\tENABLE_NS_ASSERTIONS = NO;
\t\t\t\tENABLE_STRICT_OBJC_MSGSEND = YES;
\t\t\t\tGCC_NO_COMMON_BLOCKS = YES;
\t\t\t\tGCC_WARN_ABOUT_RETURN_TYPE = YES_ERROR;
\t\t\t\tGCC_WARN_UNINITIALIZED_AUTOS = YES_AGGRESSIVE;
\t\t\t\tGCC_WARN_UNUSED_FUNCTION = YES;
\t\t\t\tGCC_WARN_UNUSED_VARIABLE = YES;
\t\t\t\tMACOSX_DEPLOYMENT_TARGET = 14.0;
\t\t\t\tSDKROOT = macosx;
\t\t\t};
\t\t\tname = Release;
\t\t};
\t\tBA0000030000000000000001 /* Debug */ = {
\t\t\tisa = XCBuildConfiguration;
\t\t\tbuildSettings = {
\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = "c++23";
\t\t\t\tCLANG_CXX_LIBRARY = "libc++";
\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;
\t\t\t\tEXECUTABLE_NAME = KanVerse_Kreator;
\t\t\t\tHEADER_SEARCH_PATHS = "$(SRCROOT)/../KanVerse_Core/Include";
\t\t\t\tLIBRARY_SEARCH_PATHS = "$(BUILT_PRODUCTS_DIR)";
\t\t\t\tOTHER_LDFLAGS = "-lKanVerse_Core -framework Cocoa -framework AppKit";
\t\t\t\tPRODUCT_NAME = KanVerse_Kreator;
\t\t\t};
\t\t\tname = Debug;
\t\t};
\t\tBA0000040000000000000001 /* Release */ = {
\t\t\tisa = XCBuildConfiguration;
\t\t\tbuildSettings = {
\t\t\t\tCLANG_CXX_LANGUAGE_STANDARD = "c++23";
\t\t\t\tCLANG_CXX_LIBRARY = "libc++";
\t\t\t\tCLANG_ENABLE_OBJC_ARC = YES;
\t\t\t\tEXECUTABLE_NAME = KanVerse_Kreator;
\t\t\t\tHEADER_SEARCH_PATHS = "$(SRCROOT)/../KanVerse_Core/Include";
\t\t\t\tLIBRARY_SEARCH_PATHS = "$(BUILT_PRODUCTS_DIR)";
\t\t\t\tOTHER_LDFLAGS = "-lKanVerse_Core -framework Cocoa -framework AppKit";
\t\t\t\tPRODUCT_NAME = KanVerse_Kreator;
\t\t\t};
\t\t\tname = Release;
\t\t};
/* End XCBuildConfiguration section */

/* Begin XCConfigurationList section */
\t\tB80000010000000000000001 /* Build configuration list for PBXProject "KanVerse_Kreator" */ = {
\t\t\tisa = XCConfigurationList;
\t\t\tbuildConfigurations = (
\t\t\t\tBA0000010000000000000001 /* Debug */,
\t\t\t\tBA0000020000000000000001 /* Release */,
\t\t\t);
\t\t\tdefaultConfigurationIsVisible = 0;
\t\t\tdefaultConfigurationName = Release;
\t\t};
\t\tB80000020000000000000001 /* Build configuration list for PBXNativeTarget "KanVerse_Kreator" */ = {
\t\t\tisa = XCConfigurationList;
\t\t\tbuildConfigurations = (
\t\t\t\tBA0000030000000000000001 /* Debug */,
\t\t\t\tBA0000040000000000000001 /* Release */,
\t\t\t);
\t\t\tdefaultConfigurationIsVisible = 0;
\t\t\tdefaultConfigurationName = Release;
\t\t};
/* End XCConfigurationList section */

\t};
\trootObject = B90000010000000000000001 /* Project object */;
}
"""

WORKSPACE_DATA = """<?xml version="1.0" encoding="UTF-8"?>
<Workspace version="1.0">
   <FileRef location="group:Source/KanVerse_Core/KanVerse_Core.xcodeproj"></FileRef>
   <FileRef location="group:Source/KanVerse_Kreator/KanVerse_Kreator.xcodeproj"></FileRef>
</Workspace>
"""


def main() -> None:
    repo_root = Path(__file__).resolve().parent.parent

    core_pbxproj = repo_root / "Source/KanVerse_Core/KanVerse_Core.xcodeproj/project.pbxproj"
    kreator_pbxproj = repo_root / "Source/KanVerse_Kreator/KanVerse_Kreator.xcodeproj/project.pbxproj"
    workspace_data = repo_root / "KanVerse.xcworkspace/contents.xcworkspacedata"

    core_pbxproj.parent.mkdir(parents=True, exist_ok=True)
    kreator_pbxproj.parent.mkdir(parents=True, exist_ok=True)
    workspace_data.parent.mkdir(parents=True, exist_ok=True)

    core_pbxproj.write_text(CORE_PBXPROJ, encoding="utf-8")
    kreator_pbxproj.write_text(KREATOR_PBXPROJ, encoding="utf-8")
    workspace_data.write_text(WORKSPACE_DATA, encoding="utf-8")

    print(f"Wrote {core_pbxproj}")
    print(f"Wrote {kreator_pbxproj}")
    print(f"Wrote {workspace_data}")


if __name__ == "__main__":
    main()
