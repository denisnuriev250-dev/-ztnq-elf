ifdef PS5_PAYLOAD_SDK
    include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
else
    $(error PS5_PAYLOAD_SDK is undefined)
endif

ELF := ztnq_ruiner3.elf

CFLAGS := -Wall -O2

all: $(ELF)

$(ELF): ztnq_ruiner3.c
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(ELF)
