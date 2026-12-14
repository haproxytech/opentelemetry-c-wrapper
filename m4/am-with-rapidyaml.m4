dnl am-with-rapidyaml.m4 by Miroslav Zagorac <mzagorac@haproxy.com>
dnl
AC_DEFUN([AX_WITH_RAPIDYAML], [
	AS_IF(
		[test "${with_rapidyaml}" != "no"],
		[
			HAVE_RAPIDYAML=
			RAPIDYAML_CXXFLAGS=
			RAPIDYAML_CPPFLAGS=
			RAPIDYAML_LDFLAGS=
			RAPIDYAML_LIBS=
			RAPIDYAML_INCLUDEDIR=

			AS_IF(
				[test "${with_rapidyaml}" != "yes" && test "${with_rapidyaml}" != "check"],
				[
					RAPIDYAML_CPPFLAGS="-I${with_rapidyaml}/include"
					AX_FIND_LIBDIR([${with_rapidyaml}], [ryml], [_rapidyaml_libdir])
					RAPIDYAML_LDFLAGS="-L${_rapidyaml_libdir:-${with_rapidyaml}/lib}"
				],
				[
					dnl rapidyaml is installed with the OTel C++ SDK, so that
					dnl prefix is searched first; the wrapper's own install
					dnl prefix remains the fallback.
					AS_IF(
						[test "${with_opentelemetry}" != "yes" && test "${with_opentelemetry}" != "check" && test "${with_opentelemetry}" != "no"],
						[
							RAPIDYAML_CPPFLAGS="-I${with_opentelemetry}/include"
							AX_FIND_LIBDIR([${with_opentelemetry}], [ryml], [_rapidyaml_libdir])
							RAPIDYAML_LDFLAGS="-L${_rapidyaml_libdir:-${with_opentelemetry}/lib}"
						],
						[]
					)
					AS_IF(
						[test "${prefix}" != "NONE"],
						[
							RAPIDYAML_CPPFLAGS="${RAPIDYAML_CPPFLAGS} -I${prefix}/include"
							AX_FIND_LIBDIR([${prefix}], [ryml], [_rapidyaml_libdir])
							RAPIDYAML_LDFLAGS="${RAPIDYAML_LDFLAGS} -L${_rapidyaml_libdir:-${prefix}/lib}"
						],
						[]
					)
				]
			)

			dnl Treat third-party headers as system headers so their diagnostics
			dnl are not promoted to errors by the project's strict warning posture.
			RAPIDYAML_CPPFLAGS=`printf '%s' "${RAPIDYAML_CPPFLAGS}" | sed -e 's/^-I/-isystem /' -e 's/ -I/ -isystem /g'`

			AX_VARIABLES_STORE

			CPPFLAGS="${_saved_cppflags} ${RAPIDYAML_CPPFLAGS}"
			LDFLAGS="${_saved_ldflags} ${RAPIDYAML_LDFLAGS}"
			LIBS="${_saved_libs} ${RAPIDYAML_LIBS} -lryml"

			AC_LANG_PUSH([C++])

			AC_CHECK_HEADER(
				[ryml_std.hpp],
				[AC_DEFINE([HAVE_RYML_STD_HPP], [1], [Define to 1 if you have the <ryml_std.hpp> header file.])],
				[AC_MSG_ERROR([Rapid YAML header file not found])],
				[]
			)
			AC_LINK_IFELSE(
				[
					AC_LANG_PROGRAM(
						[[#include <ryml.hpp>]
						 [#include <ryml_std.hpp>]],
						[[ryml::Tree tree;]]
					)
				],
				[
					RAPIDYAML_LIBS="${RAPIDYAML_LIBS} -lryml"
					HAVE_RAPIDYAML=yes
				],
				[AC_MSG_ERROR([Rapid YAML library not found])]
			)

			AC_LANG_POP([C++])

			AX_VARIABLES_RESTORE

			AC_MSG_NOTICE([Rapid YAML environment variables:])
			AC_MSG_NOTICE([  RAPIDYAML_CXXFLAGS=${RAPIDYAML_CXXFLAGS}])
			AC_MSG_NOTICE([  RAPIDYAML_CPPFLAGS=${RAPIDYAML_CPPFLAGS}])
			AC_MSG_NOTICE([  RAPIDYAML_LDFLAGS=${RAPIDYAML_LDFLAGS}])
			AC_MSG_NOTICE([  RAPIDYAML_LIBS=${RAPIDYAML_LIBS}])
			AC_MSG_NOTICE([  RAPIDYAML_INCLUDEDIR=${RAPIDYAML_INCLUDEDIR}])

			AC_SUBST([RAPIDYAML_CXXFLAGS])
			AC_SUBST([RAPIDYAML_CPPFLAGS])
			AC_SUBST([RAPIDYAML_LDFLAGS])
			AC_SUBST([RAPIDYAML_LIBS])
			AC_SUBST([RAPIDYAML_INCLUDEDIR])
		],
		[AC_MSG_NOTICE([Rapid YAML not used])]
	)
])

AC_DEFUN([AX_WITH_ABSEIL], [
	ABSL_LIBS=

	AS_IF(
		[test "${with_rapidyaml}" != "no"],
		[
			AX_PATH_PKGCONFIG([check])
			AC_MSG_CHECKING([for absl_log_internal_check_op])
			AS_IF(
				[PKG_CONFIG_PATH=${PKG_CONFIG_PATH} pkg-config --exists absl_log_internal_check_op 2>/dev/null],
				[
					ABSL_LIBS="`PKG_CONFIG_PATH=${PKG_CONFIG_PATH} pkg-config --libs absl_log_internal_check_op`"
					AC_MSG_RESULT([yes])
				],
				[AC_MSG_RESULT([no])]
			)
		],
		[]
	)

	AC_SUBST([ABSL_LIBS])
])
