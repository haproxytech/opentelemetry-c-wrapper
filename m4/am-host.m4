dnl am-host.m4 by Miroslav Zagorac <mzagorac@haproxy.com>
dnl
AC_DEFUN([AX_DEFAULT_LIBDIR], [
	AC_REQUIRE([AC_CANONICAL_HOST])
	AC_REQUIRE([AC_PROG_CC])

	AS_IF(
		[test "${cross_compiling}" = "no" -a "${build}" = "${host}" -a "${libdir}" = '${exec_prefix}/lib'],
		[
			dnl Inspect saved arguments because compiler checks replace them.
			_libdir_explicit=$(
				eval "set -- ${ac_configure_args}"
				for _loop_arg; do
					AS_CASE(
						[${_loop_arg}],
						[-libdir*|--libd*], [echo true; break],
						[]
					)
				done
			)
			AS_IF(
				[test "${_libdir_explicit}" != "true"],
				[
					AS_CASE(
						[${host_os}],
						[linux*],
						[
							AC_CACHE_CHECK(
								[for native Linux distribution],
								[ax_cv_linux_distribution],
								[
									ax_cv_linux_distribution=$(
										ID=
										ID_LIKE=
										if test -r /etc/os-release; then
											. /etc/os-release
										elif test -r /usr/lib/os-release; then
											. /usr/lib/os-release
										fi
										echo "${ID} ${ID_LIKE}"
									)
								]
							)
							_libdir_lib64=
							for _loop_id in ${ax_cv_linux_distribution}; do
								AS_CASE(
									[${_loop_id}],
									[rhel|fedora|almalinux|centos|ol|rocky|navix|suse|sles|opensuse-leap], [_libdir_lib64=true],
									[]
								)
							done
							AS_IF(
								[test "${_libdir_lib64}" = "true"],
								[
									AC_COMPUTE_INT([_sizeof_void_p], [(long int)(sizeof(void *))], [], [_sizeof_void_p=0])
									AS_IF(
										[test "${_sizeof_void_p}" -eq 8],
										[libdir='${exec_prefix}/lib64']
									)
								]
							)
						],
						[]
					)
				]
			)
		]
	)
])

AC_DEFUN([AX_HOST], [
	dnl Get current date and time.
	dnl
	DATE=`date`

	dnl Get canonical host.
	dnl
	AC_CANONICAL_HOST
	AC_DEFINE_UNQUOTED([OSTYPE], ["${host}"], [Guessed OS type.])

	dnl Posix variants
	dnl
	AC_USE_SYSTEM_EXTENSIONS

	dnl because ${${host_os%-*}##*-} does not work on stupid bash...
	dnl
	_host_os=${host_os%-*}
	_host_os=${_host_os##*-}

	AS_CASE(
		[${host_os}],
		[*osf*],
		[
			AS_IF(
				[test "${stdc_defined}" = "yes"],
				[],
				[AC_DEFINE([__STDC__], [1], [Define to 1 if you use ANSI C compiler.])]
			)
			AC_DEFINE([_REENTRANT], [1], [Define to 1 only for OSF Unix.])
			AC_DEFINE([ANSI_FUNC], [1], [Define to 1 if you use ANSI C compiler.])
			AC_DEFINE([OSF], [1], [Define to 1 for OSF Unix.])
		],
		[*solaris*],
		[
			AC_DEFINE([ANSI_FUNC], [1], [Define to 1 if you use ANSI C compiler.])
			AC_DEFINE([SOLARIS], [1], [Define to 1 for Solaris UNIX system.])
		],
		[*sunos*],
		[
			AC_DEFINE([SUNOS], [1], [Define to 1 for SUNOS UNIX system.])
		],
		[*linux*],
		[
			AC_DEFINE([LINUX], [1], [Define to 1 for Linux system.])
		],
		[]
	)
])
