# Copyright (c) Microsoft Corporation.
#===----------------------------------------------------------------------===##
#
# Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
# See https://llvm.org/LICENSE.txt for license information.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#
#===----------------------------------------------------------------------===##

from enum import auto, Flag
from itertools import chain
import copy
import os
import shutil

from lit.Test import Result, SKIPPED, Test, UNSUPPORTED
from libcxx.test.dsl import Feature
import lit.TestRunner

_compilerPathCache: dict[str, str | None] = dict()


class TestType(Flag):
    UNKNOWN = auto()
    COMPILE = auto()
    LINK = auto()
    RUN = auto()
    PASS = auto()
    FAIL = auto()


class STLTest(Test):
    compilerNotFound: set[str] = set()

    def __init__(self, suite, pathInSuite, litConfig, testConfig, envlstEntry, envNum):
        self.envNum = envNum
        self.envlstEntry = envlstEntry
        super().__init__(suite, pathInSuite, testConfig, None)

    def configureTest(self, litConfig):
        # The TestingConfig is shared by all tests in a directory (and by all tests in a batch that lit sends to a
        # worker process), so we need a private copy before _addCustomFeature() adds per-test features.
        self.config = copy.copy(self.config)
        self.config.available_features = set(self.config.available_features)

        self.compileFlags = []
        self.cxx = None
        self.env = {}
        self.expectedToFail = False
        self.fileDependencies = []
        self.flags = []
        self.linkFlags = []
        self.testType = TestType.UNKNOWN

        result = self._configureExpectedResult(litConfig)
        if result:
            return result

        result = self._handleEnvlst(litConfig)
        if result:
            return result

        self._parseTest()
        self._parseFlags(litConfig)

        missing_required_features = self.getMissingRequiredFeatures()
        if missing_required_features:
            msg = ', '.join(missing_required_features)
            return Result(UNSUPPORTED, f"Test requires the following unavailable features: {msg}")

        unsupported_features = self.getUnsupportedFeatures()
        if unsupported_features:
            msg = ', '.join(unsupported_features)
            return Result(UNSUPPORTED, f"Test does not support the following features and/or targets: {msg}")

        if not self.isWithinFeatureLimits():
            msg = ', '.join(self.config.limit_to_features)
            return Result(UNSUPPORTED,
                          f"Test does not require any of the features specified in limit_to_features: {msg}")

        if 'test-only-edg' in self.config.available_features and 'edg' not in self.requires:
            return Result(UNSUPPORTED, 'We run only /BE tests with the test-only-edg flag')

        # TRANSITION, google/sanitizers#328: clang-cl does not support /MDd or /MTd with ASan
        if ('clang' in self.config.available_features and 'asan' in self.config.available_features and
            ('MTd' in self.config.available_features or 'MDd' in self.config.available_features)):
            return Result(UNSUPPORTED, 'clang does not support debug variants of the STL with ASan')

        self._configureTestType()
        testTypeIsBuild = TestType.COMPILE in self.testType or TestType.LINK in self.testType

        # This test can be expected to fail because of expected_results.txt or an XFAIL directive in the test file.
        self.expectedToFail = bool(self.expectedResult and self.expectedResult.isFailure) or self.isExpectedToFail()

        # 1. If this isn't expected to fail, setting self.xfails to [] will leave the result as PASS or FAIL.
        # 2. If this is expected to fail, and it's a build test, the failure must be expected during the build phase.
        #    Setting self.xfails to ['*'] will tell LLVM lit to turn the result into XPASS or XFAIL.
        # 3. If this is expected to fail, and we're configured to build and run it, then we also want XPASS or XFAIL.
        # 4. If this is expected to fail, it's a runtime test, and we're configured to only build it, then we don't
        #    know whether the failure is expected during the build phase or the run phase. Setting self.xfails to []
        #    will lead to the result being PASS or XFAIL, which is desirable. If it builds, STLTestFormat.execute()
        #    will return PASS. As self.xfails is [], LLVM lit leaves PASS unaltered. If it doesn't build,
        #    STLTestFormat.execute() will notice that test.expectedToFail was set to True here, then it will
        #    update test.xfails to ['*'] before returning FAIL. That will cause LLVM lit to produce XFAIL.
        self.xfails = ['*'] if self.expectedToFail and (testTypeIsBuild or not litConfig.build_only) else []

        return None

    def _parseTest(self):
        additionalCompileFlags: list[str] = []
        fileDependencies: list[str] = []
        parsers = [
            lit.TestRunner.IntegratedTestKeywordParser('FILE_DEPENDENCIES:',
                                                       lit.TestRunner.ParserKind.LIST,
                                                       initial_value=fileDependencies),
            lit.TestRunner.IntegratedTestKeywordParser('ADDITIONAL_COMPILE_FLAGS:',
                                                       lit.TestRunner.ParserKind.SPACE_LIST,
                                                       initial_value=additionalCompileFlags)
        ]

        for feature in self.config.available_features:
            parser = lit.TestRunner.IntegratedTestKeywordParser(
                f"ADDITIONAL_COMPILE_FLAGS({feature}):",
                lit.TestRunner.ParserKind.SPACE_LIST,
                initial_value=additionalCompileFlags,
            )
            parsers.append(parser)

        lit.TestRunner.parseIntegratedTestScript(self, additional_parsers=parsers, require_script=False)
        self.compileFlags.extend(additionalCompileFlags)
        self.fileDependencies.extend(fileDependencies)

    def _configureTestType(self):
        self.testType = TestType.UNKNOWN
        filename = self.path_in_suite[-1]

        if filename.endswith('.fail.cpp'):
            self.testType |= TestType.FAIL
        elif filename.endswith('.pass.cpp'):
            self.testType |= TestType.PASS
        else:
            self.testType |= TestType.PASS

        shortenedFlags = [flag[1:] for flag in chain(self.flags, self.compileFlags, self.linkFlags)]
        if 'analyze:only' in shortenedFlags or 'c' in shortenedFlags or \
                filename.endswith(('.compile.pass.cpp', '.compile.fail.cpp')):
            self.testType |= TestType.COMPILE
        elif filename.endswith(('.link.pass.cpp', '.link.fail.cpp')):
            self.testType |= TestType.LINK
        elif filename.endswith(('run.fail.cpp','run.pass.cpp')):
            self.testType |= TestType.RUN
        elif filename.endswith('.fail.cpp'):
            self.testType |= TestType.COMPILE
        elif filename.endswith('.pass.cpp'):
            self.testType |= TestType.RUN
        else:
            self.testType |= TestType.RUN

        self.testType &= ~TestType.UNKNOWN

    def getTestName(self):
        return f"{'/'.join(self.path_in_suite[:-1])}:{self.envNum}"

    def getFullName(self):
        return f'{self.suite.config.name} :: {self.getTestName()}'

    def getSourcePath(self):
        return os.path.normpath(super().getSourcePath())

    def getExecDir(self):
        execDir, _ = lit.TestRunner.getTempPaths(self)
        execDir = os.path.join(execDir, self.envNum)
        return os.path.normpath(execDir)

    def getTempPaths(self):
        tmpDir = self.getExecDir()
        tmpBase = os.path.join(tmpDir, self.path_in_suite[-2])
        return tmpDir, os.path.normpath(tmpBase)

    def _configureExpectedResult(self, litConfig):
        testName = self.getTestName()
        self.expectedResult = None

        if testName in litConfig.expected_results.get(self.config.name, dict()):
            self.expectedResult = litConfig.expected_results[self.config.name][testName]
        else:
          currentPrefix = ""
          for prefix, result in litConfig.expected_results.get(self.config.name, dict()).items():
              if testName == prefix:
                  self.expectedResult = result
                  break
              elif testName.startswith(prefix) and len(prefix) > len(currentPrefix):
                  currentPrefix = prefix
                  self.expectedResult = result

        if self.expectedResult is not None:
            if self.expectedResult == SKIPPED:
                return Result(SKIPPED, 'This test was explicitly marked as skipped')
        elif self.config.unsupported:
            return Result(UNSUPPORTED, 'This test was marked as unsupported by a lit.cfg')

        return None

    def _handleEnvlst(self, litConfig):
        envCompiler = self.envlstEntry.getEnvVal('PM_COMPILER', 'cl')

        if self.config.runPLTags and not self.envlstEntry.hasAnyTag(self.config.runPLTags):
            return Result(SKIPPED, f'This test was skipped because its tags {self.envlstEntry._env_tags!s}'
                                   f' do not match any of the selected tags {self.config.runPLTags!s}')

        if self.config.runPLNotags and self.envlstEntry.hasAnyTag(self.config.runPLNotags):
            return Result(SKIPPED, f'This test was skipped because its tags {self.envlstEntry._env_tags!s}'
                                   f' match any of the excluded tags {self.config.runPLNotags!s}')

        cxx = None
        if os.path.isfile(envCompiler):
            cxx = envCompiler
        else:
            cxx = _compilerPathCache.get(envCompiler, None)

            if not cxx:
                searchPaths = self.config.environment['PATH']
                cxx = shutil.which(envCompiler, path=searchPaths)
                _compilerPathCache[envCompiler] = cxx

        if not cxx:
            if envCompiler not in self.compilerNotFound:
                self.compilerNotFound.add(envCompiler)
                litConfig.warning(f'Could not find: {envCompiler!r}')
            return Result(SKIPPED,
                          f'This test was skipped because the compiler, "{envCompiler}", could not be found')

        self.flags = copy.deepcopy(litConfig.flags[self.config.name])
        self.compileFlags = copy.deepcopy(litConfig.compile_flags[self.config.name])
        self.linkFlags = copy.deepcopy(litConfig.link_flags[self.config.name])

        self.compileFlags.extend(self.envlstEntry.getEnvVal('PM_CL', '').split())
        self.linkFlags.extend(self.envlstEntry.getEnvVal('PM_LINK', '').split())

        targetArch = litConfig.target_arch.casefold()
        if ('clang'.casefold() in os.path.basename(cxx).casefold()):
            self._addCustomFeature('clang')
            self._addCustomFeature('gcc-style-warnings')
            self._addCustomFeature('character-conversion-warnings')

            if (targetArch == 'x64'.casefold()):
                self.compileFlags.append('-m64')
            elif (targetArch == 'x86'.casefold()):
                self.compileFlags.append('-m32')
            elif (targetArch == 'arm64'.casefold()):
                self.compileFlags.append('--target=arm64-pc-windows-msvc')
            elif (targetArch == 'arm64ec'.casefold()):
                self.compileFlags.append('--target=arm64ec-pc-windows-msvc')
                # TRANSITION, GH-5825: As of Clang 20, compiling with `-fuse-ld=link` (avoiding lld-link)
                # appears to be critically necessary for unknown reasons.
                self.compileFlags.append('-fuse-ld=link')
                self.linkFlags.append('/machine:arm64ec')
        elif ('nvcc'.casefold() in os.path.basename(cxx).casefold()):
            self._addCustomFeature('nvcc')

            # nvcc only supports targeting x64
            self.requires.append('x64')
        else:
            self._addCustomFeature('cl-style-warnings')

            if (targetArch == 'arm64ec'.casefold()):
                self.compileFlags.append('/arm64EC')
                self.linkFlags.append('/machine:arm64ec')

                # TRANSITION, Windows SDK 10.0.28000 emits
                # "warning C28301: No annotations for first declaration of 'meow'"
                # for various intrinsics when building for ARM64EC.
                self.compileFlags.append('/wd28301')

        self.cxx = os.path.normpath(cxx)
        return None

    def _addCustomFeature(self, name):
        actions = Feature(name).getActions(self.config)
        for action in actions:
            action.applyTo(self.config)

    def _parseFlags(self, litConfig):
        foundStd = False
        foundCRT = False
        afterAnalyzePlugin = False
        for flag in chain(self.flags, self.compileFlags, self.linkFlags):
            if afterAnalyzePlugin:
                if 'EspXEngine.dll'.casefold() in flag.casefold():
                    self._addCustomFeature('espxengine')
                afterAnalyzePlugin = False

            if flag[1:5] == 'std:':
                foundStd = True
                if flag[5:] == 'c++latest':
                    self._addCustomFeature('c++23')
                    self._addCustomFeature('std-at-least-c++23')
                    self._addCustomFeature('std-at-least-c++20')
                    self._addCustomFeature('std-at-least-c++17')
                elif flag[5:] == 'c++20':
                    self._addCustomFeature('c++20')
                    self._addCustomFeature('std-at-least-c++20')
                    self._addCustomFeature('std-at-least-c++17')
                elif flag[5:] == 'c++17':
                    self._addCustomFeature('c++17')
                    self._addCustomFeature('std-at-least-c++17')
                elif flag[5:] == 'c++14':
                    self._addCustomFeature('c++14')
            elif flag[1:11] == 'fsanitize=':
                for sanitizer in flag[11:].split(','):
                    if sanitizer == 'address':
                        self._addCustomFeature('asan')
                    elif sanitizer == 'undefined':
                        self.requires.append('ubsan') # available for x64, see features.py
                    else:
                        pass # :shrug: good luck!
            elif flag[1:] == 'clr:pure':
                self.requires.append('clr_pure') # TRANSITION, GH-798
            elif flag[1:] == 'clr':
                self.requires.append('clr') # TRANSITION, GH-797
            elif flag[1:] == 'BE':
                self.requires.append('edg') # available for x64, see features.py
            elif flag[1:] == 'arch:AVX2':
                self.requires.append('arch_avx2') # available for x86 and x64, see features.py
            elif flag[1:] == 'D_CALL_ALL_X64_VECTOR_ALGORITHMS_ON_ARM64EC':
                self.requires.append('arm64ec')
            elif flag[1:] == 'MDd':
                self._addCustomFeature('MDd')
                self._addCustomFeature('debug_CRT')
                self._addCustomFeature('dynamic_CRT')
                foundCRT = True
            elif flag[1:] == 'MD':
                self._addCustomFeature('MD')
                self._addCustomFeature('dynamic_CRT')
                foundCRT = True
            elif flag[1:] == 'MTd':
                self._addCustomFeature('MTd')
                self._addCustomFeature('debug_CRT')
                self._addCustomFeature('static_CRT')
                foundCRT = True
            elif flag[1:] == 'MT':
                self._addCustomFeature('MT')
                self._addCustomFeature('static_CRT')
                foundCRT = True
            elif flag[1:] == 'analyze:plugin':
                afterAnalyzePlugin = True

        if not foundStd:
            self._addCustomFeature('c++14')

        if not foundCRT:
            self._addCustomFeature('MT')
            self._addCustomFeature('static_CRT')

        # Clang doesn't know how to link in the VS version of the ASan runtime automatically
        if 'asan' in self.config.available_features and 'clang' in self.config.available_features:
            self.linkFlags.append("/INFERASANLIBS")

        # code analysis settings
        if 'espxengine' in self.config.available_features:
            self.compileFlags.extend(["/analyze:rulesetdirectory", ';'.join(litConfig.ruleset_dirs[self.config.name])])
            self.env['Esp.AnnotationBuildLevel'] = 'Ignore'

class LibcxxTest(STLTest):
    def getTestName(self):
        return f"{'/'.join(self.path_in_suite)}:{self.envNum}"

    def getExecDir(self):
        execDir, _ = lit.TestRunner.getTempPaths(self)
        execDir = os.path.join(execDir, f'{self.path_in_suite[-1]}.dir')
        execDir = os.path.join(execDir, self.envNum)
        return os.path.normpath(execDir)

    def getTempPaths(self):
        tmpDir = self.getExecDir()
        tmpBase = os.path.join(tmpDir, self.path_in_suite[-1])
        tmpBase = tmpBase.removesuffix('.cpp')
        return tmpDir, os.path.normpath(tmpBase)
