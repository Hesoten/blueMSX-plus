#ifndef VLM5030_h
#define VLM5030_h

typedef void* sound_stream;
typedef int stream_sample_t;
extern void stream_update(sound_stream,int);

struct vlm5030_info;

/* stream: passed to stream_update on a speech start; NULL never syncs */
struct vlm5030_info *vlm5030_start(int clock, sound_stream stream);
void vlm5030_destroy(struct vlm5030_info *chip);

/* buffer NULL advances the chip without generating samples */
void vlm5030_update_callback(struct vlm5030_info *chip, stream_sample_t *_buffer, int length);

void vlm5030_copy_state(struct vlm5030_info *dst, const struct vlm5030_info *src);

/* LoadState returns 0 when the state has no such section */
int  vlm5030_LoadState(struct vlm5030_info *chip, const char *section);
void vlm5030_SaveState(struct vlm5030_info *chip, const char *section);


struct VLM5030interface
{
	int memory_region;  /* memory region of speech rom    */
	int memory_size;    /* memory size of speech rom (0=memory region length) */
};

/* set speech rom address */
void VLM5030_set_rom(struct vlm5030_info *chip, void *speech_rom, int length);

/* get BSY pin level */
int VLM5030_BSY(struct vlm5030_info *chip);
/* latch contoll data */
void VLM5030_data_w(struct vlm5030_info *chip, unsigned char data);
/* set RST pin level : reset / set table address A8-A15; busy decides the reset */
void VLM5030_RST(struct vlm5030_info *chip, int pin, int busy);
/* set VCU pin level : ?? unknown */
void VLM5030_VCU(struct vlm5030_info *chip, int pin);
/* set ST pin level  : set table address A0-A7 / start speech */
void VLM5030_ST(struct vlm5030_info *chip, int pin);

#endif
