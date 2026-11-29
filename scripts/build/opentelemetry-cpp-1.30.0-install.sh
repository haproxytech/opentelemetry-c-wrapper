#!/bin/sh -ux
#
# Copyright 2026 HAProxy Technologies, Miroslav Zagorac <mzagorac@haproxy.com>
#
SH_PKG_URL="https://github.com/open-telemetry/opentelemetry-cpp/archive/refs/tags/v1.30.0.tar.gz"

. "$(realpath "$(dirname "${0}")")/common.sh"


# find_package(ryml) is disabled because the SDK does not check the ryml
# version, so a stale ryml in the prefix would silently override the pinned
# one; the pinned version is always fetched and built instead.
#
# AWS-LC, curl and zlib are taken as installed packages: a static build finds
# the archives that build-bundle.sh installed into the prefix beforehand, a
# dynamic build finds the shared objects there, or falls back to the ones of
# the system.
#
# A bundle build leaves abseil, protobuf, gRPC and nlohmann json to the SDK,
# which compiles the pinned versions itself and installs them into the prefix,
# so that an installation of them found elsewhere never takes their place.
#
if test "${SH_OPT_BUNDLE}" = "true"; then
	SH_CMAKE_ARGS="${SH_CMAKE_ARGS} -DCMAKE_DISABLE_FIND_PACKAGE_gRPC=ON"
	SH_CMAKE_ARGS="${SH_CMAKE_ARGS} -DCMAKE_DISABLE_FIND_PACKAGE_Protobuf=ON"
	SH_CMAKE_ARGS="${SH_CMAKE_ARGS} -DCMAKE_DISABLE_FIND_PACKAGE_absl=ON"
	SH_CMAKE_ARGS="${SH_CMAKE_ARGS} -DCMAKE_DISABLE_FIND_PACKAGE_nlohmann_json=ON"
fi

# rapidyaml 0.16.0 uses .*cpp to filter c4core files before installing headers.
# This also matches the opentelemetry-cpp directory name, excluding all c4core
# headers.  Change the filter to exclude only files ending in .cpp or .natvis.
#
_var_ryml_src="${PWD}/_deps/ryml-src"

if test ! -f "${_var_ryml_src}/ext/c4core.cmake"; then
	_var_ryml_tag="$(awk -F= '/^ryml=/ { print $2 }' ../third_party_release)"

	if test -z "${_var_ryml_tag}"; then
		echo "ERROR: ryml version not found in ../third_party_release" >&2
		exit ${SH_EX_NOINPUT}
	fi

	_var_ryml_pkg="rapidyaml.${_var_ryml_tag}.src.tgz"

	test -f "${_var_ryml_pkg}" || \
		wget "https://github.com/biojppm/rapidyaml/releases/download/${_var_ryml_tag}/${_var_ryml_pkg}" -O "${_var_ryml_pkg}"

	tar xf "${_var_ryml_pkg}"
	mkdir -p "$(dirname "${_var_ryml_src}")"
	rm -rf "${_var_ryml_src}"
	mv "rapidyaml.${_var_ryml_tag}" "${_var_ryml_src}"
fi

sed -i 's/REGEX \.\*cpp)/REGEX "[.](cpp|natvis)$")/' "${_var_ryml_src}/ext/c4core.cmake"

SH_CMAKE_ARGS="${SH_CMAKE_ARGS} -DFETCHCONTENT_SOURCE_DIR_RYML=${_var_ryml_src}"

sh_configure_cmake \
	-DOTELCPP_BUILD_PACKAGE=ON \
	-DCMAKE_DISABLE_FIND_PACKAGE_ryml=ON \
	-DCMAKE_CXX_STANDARD=17 \
	-DOPENSSL_ROOT_DIR="${SH_ARG_PREFIX}" \
	-DOPENSSL_USE_STATIC_LIBS="${SH_STATIC_LIBS}" \
	-DCURL_USE_STATIC_LIBS="${SH_STATIC_LIBS}" \
	-DZLIB_USE_STATIC_LIBS="${SH_STATIC_LIBS}" \
	-DOTELCPP_WITH_ABI_VERSION_1=OFF \
	-DOTELCPP_WITH_ABI_VERSION_2=ON \
	-DOTELCPP_WITH_CONFIGURATION=ON \
	-DOTELCPP_INSTALL=ON \
	-DOTELCPP_WITH_NO_DEPRECATED_CODE=ON \
	-DOTELCPP_WITH_OTLP_GRPC=ON \
	-DOTELCPP_WITH_OTLP_HTTP=ON \
	-DOTELCPP_WITH_OTLP_FILE=ON \
	-DOTELCPP_WITH_OTLP_HTTP_COMPRESSION=ON \
	-DOTELCPP_WITH_ZIPKIN=ON \
	-DOTELCPP_WITH_ELASTICSEARCH=ON \
	-DOTELCPP_VERSIONED_LIBS=${SH_SHARED_LIBS} \
	-DOTELCPP_WITH_ASYNC_EXPORT_PREVIEW=ON \
	-DOTELCPP_WITH_THREAD_INSTRUMENTATION_PREVIEW=ON \
	-DOTELCPP_WITH_METRICS_EXEMPLAR_PREVIEW=ON \
	-DOTELCPP_WITH_OPENTRACING=OFF \
	-DOTELCPP_WITH_BENCHMARK=OFF \
	-DOTELCPP_WITH_EXAMPLES=OFF \
	-DOTELCPP_WITH_FUNC_TESTS=OFF \
	-DOTELCPP_BUILD_TESTING=OFF
sh_make || exit ${SH_EX_SOFTWARE}

# rapidyaml and c4core have errors in the cmake installation part and install
# the library in the lib directory instead of in lib64 (on linux systems that
# use the lib64 directory as the destination for the libraries).  That's why
# these libraries are explicitly transferred to the right destination.
#
# If the variable SH_LIBDIR_EXT is not set (that is where the destination
# directory for libraries is lib and not lib64), then nothing is done here.
#
if test -n "${SH_LIBDIR_EXT}"; then
	for _var_file in "${SH_LIBDIR}/cmake/"*/*; do
		sed -i "s#/lib/#/lib${SH_LIBDIR_EXT}/#g" "${_var_file}"
	done

	mv "${SH_LIBDIR}/cmake/"*     "${SH_LIBDIR}${SH_LIBDIR_EXT}/cmake"
	mv "${SH_LIBDIR}/pkgconfig/"* "${SH_LIBDIR}${SH_LIBDIR_EXT}/pkgconfig"
	mv "${SH_LIBDIR}/"*.so*       "${SH_LIBDIR}${SH_LIBDIR_EXT}"
	mv "${SH_LIBDIR}/"*.a         "${SH_LIBDIR}${SH_LIBDIR_EXT}"
	rmdir -p "${SH_LIBDIR}/"*
fi
