UCRT_ROOT ?= ../../ucrt64
CORE_DIR := ..
platform := win
WITH_DYNAREC := x86_64
WITH_IPX := 1
WITH_VOODOO := 1
WITH_SDL_SOUND_WRAPPER := 1
WITH_BASSMIDI := 1
include Makefile.common
INCFLAGS += -Ideps/fmt/include -I"$(UCRT_ROOT)/include/SDL" -I"$(UCRT_ROOT)/include/opus" -I"$(UCRT_ROOT)/include"
COMMONFLAGS += -D__LIBRETRO__ -DWITH_BASSMIDI -DWITH_PINHACK -DC_SDL_SOUND -DC_IPX -DWITH_VOODOO -D__USE_W32_SOCKETS -DWIN32 -DGIT_VERSION=\"d38fcb5\" -DSVN_VERSION=\"r4494\" -mno-ms-bitfields -DNDEBUG -O3 -MMD -w
CXXFLAGS := -std=gnu++17 -DFMT_HEADER_ONLY $(INCFLAGS) $(COMMONFLAGS)
CFLAGS := -std=gnu11 $(INCFLAGS) $(COMMONFLAGS)
OBJS := $(SOURCES_CXX:.cpp=.o) $(SOURCES_C:.c=.o)
../../test.dll: $(OBJS)
	$(file >../../link.rsp,$(OBJS))
	g++.exe -fno-use-linker-plugin -o $@ @../../link.rsp -shared -Wl,--version-script=link.T -L"$(UCRT_ROOT)/lib" -lwinmm -lSDL_net -lSDL -liphlpapi -lws2_32 -lopengl32 -ldl -lmt32emu -lmpg123 -lopusfile -lvorbisfile -lshlwapi -luser32 -lgdi32 -lm
-include $(OBJS:.o=.d)
