# meson.build for library "expat".
# David Weenink 11 December 2026

# The hash salt comes from Praat's NUMrandom (XML_PRAAT_ENTROPY in expat_config.h),
# so none of expat's platform-dependent random_*.c files is compiled.
# xmltok_impl.c and xmltok_ns.c are #included by xmltok.c and must not be compiled separately.
sources_expat = '''xcs.c xmlparse.c xmlrole.c xmltok.c'''.split()
	
sources_minizip = '''unzip.c ioapi.c '''.split()

sources = sources_expat + sources_minizip

# random_rand_s.c
libexpat = static_library (
	'expat',
	sources : sources,
	include_directories : [zlib_inc, sys_inc, melder_inc, kar_inc]
)

libexpat_dep = declare_dependency (
	include_directories : include_directories('.'), link_with: libexpat
)


