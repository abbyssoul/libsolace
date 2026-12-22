"""Conan 2 recipe for libsolace.

This recipe builds the package from the sources in this repository. It is used for local development
(`conan install .`), for CI (`conan create .`) and as the base of the ConanCenter recipe in
packaging/conan-center/, which downloads release archives instead.
"""
import os
import re

from conan import ConanFile
from conan.errors import ConanInvalidConfiguration
from conan.tools.build import can_run, check_min_cppstd
from conan.tools.cmake import CMake, CMakeDeps, CMakeToolchain
from conan.tools.files import copy
from conan.tools.scm import Git, Version

required_conan_version = ">=2.0"


class LibsolaceConan(ConanFile):
    name = "libsolace"
    description = "High-performance components for mission-critical applications"
    license = "Apache-2.0"
    url = "https://github.com/abbyssoul/libsolace"
    homepage = "https://github.com/abbyssoul/libsolace"
    topics = ("HPC", "High reliability", "P10", "solace", "performance", "c++")

    package_type = "library"
    settings = "os", "arch", "compiler", "build_type"
    options = {
        "shared": [True, False],
        "fPIC": [True, False],
    }
    default_options = {
        "shared": False,
        "fPIC": True,
    }

    exports_sources = (
        "CMakeLists.txt", "LICENSE", "libsolace.pc.in",
        "cmake/*", "include/*", "src/*", "test/*", "examples/*", "fuzz/*",
    )

    @property
    def _min_cppstd(self):
        return 17

    @property
    def _compilers_minimum_version(self):
        return {
            "gcc": "8",
            "clang": "7",
            "apple-clang": "12",
            "msvc": "192",
        }

    @property
    def _with_tests(self):
        return not self.conf.get("tools.build:skip_test", default=False, check_type=bool)

    def set_version(self):
        # Release builds pass --version explicitly. Otherwise derive it from the closest git tag.
        if self.version:
            return
        try:
            describe = Git(self, self.recipe_folder).run("describe --tags --always").lstrip("v")
        except Exception:
            self.version = "0.0.0"
            return
        # `git describe` appends -<commits since tag>-g<hash>. Join those with a dot so that Conan compares the
        # commit count as a number: as one string, 0.4.1-9-gabc would sort after 0.4.1-14-gdef.
        self.version = re.sub(r"-(\d+)-g([0-9a-f]+)$", r"-\1.g\2", describe)

    def config_options(self):
        if self.settings.os == "Windows":
            del self.options.fPIC

    def configure(self):
        if self.options.shared:
            self.options.rm_safe("fPIC")

    def validate(self):
        check_min_cppstd(self, self._min_cppstd)

        minimum_version = self._compilers_minimum_version.get(str(self.settings.compiler), False)
        if minimum_version and Version(self.settings.compiler.version) < minimum_version:
            raise ConanInvalidConfiguration(
                f"{self.ref} requires C++{self._min_cppstd}, which your compiler does not support."
            )

    def build_requirements(self):
        if self._with_tests:
            self.test_requires("gtest/1.18.0")

    def generate(self):
        tc = CMakeToolchain(self)
        # project(VERSION ...) runs before the toolchain loads. Pass the version at configure time.
        tc.cache_variables["SOLACE_VERSION"] = str(self.version)
        tc.variables["SOLACE_VERSION"] = str(self.version)
        tc.cache_variables["PKG_CONFIG"] = False
        tc.cache_variables["SOLACE_BUILD_TESTS"] = self._with_tests
        tc.variables["SOLACE_BUILD_TESTS"] = self._with_tests
        tc.cache_variables["SOLACE_BUILD_EXAMPLES"] = False
        tc.generate()

        CMakeDeps(self).generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

        if self._with_tests and can_run(self):
            cmake.build(target="test_solace")
            # Run ctest directly so a failing run prints the test output, not just an exit code.
            # The timeout turns a hung test into a failure that shows its output.
            cmake.ctest(cli_args=["--output-on-failure", "--timeout", "300"])

    def package(self):
        cmake = CMake(self)
        cmake.install()
        copy(self, "LICENSE", dst=os.path.join(self.package_folder, "licenses"), src=self.source_folder)

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "libsolace")
        self.cpp_info.set_property("cmake_target_name", "libsolace::libsolace")
        self.cpp_info.libs = ["solace"]
        if self.options.shared:
            # Users of the DLL must import its data symbols (see SOLACE_DATA_API).
            self.cpp_info.defines.append("SOLACE_SHARED")
        if self.settings.os in ["Linux", "FreeBSD"]:
            self.cpp_info.system_libs.append("m")
