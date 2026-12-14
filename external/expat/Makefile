# Makefile of the library "external/expat"
# David Weenink, 14 December 2026

CPPFLAGS += -I ../../melder -I ../zlib

# The hash salt comes from Praat's NUMrandom (XML_PRAAT_ENTROPY in expat_config.h),
# so none of expat's platform-dependent random_*.c files is compiled.
# xmltok_impl.c and xmltok_ns.c are #included by xmltok.c and must not be compiled separately.
OBJECTS = xcs.o xmlparse.o xmlrole.o xmltok.o \
	unzip.o ioapi.o

.PHONY: all clean

all: libexpat.a

clean:
	$(RM) $(OBJECTS)
	$(RM) libexpat.a

libexpat.a: $(OBJECTS)
	touch libexpat.a
	rm libexpat.a
	$(AR) cq libexpat.a $(OBJECTS)
	$(RANLIB) libexpat.a
$(OBJECTS): *.h xmltok_impl.c xmltok_ns.c ../zlib/*.h ../../melder/*.h
