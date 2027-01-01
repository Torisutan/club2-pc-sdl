// The part of the Miles Sound System's mss.h that the driver uses. The function names are those in the exe's import table;
// the type names are from memory of the library's own header.
#ifndef AGESND_MILES_H
#define AGESND_MILES_H

typedef struct _DIG_DRIVER *HDIGDRIVER;
typedef struct _MDI_DRIVER *HMDIDRIVER;
typedef struct _DLSDEVICE *HDLSDEVICE;
typedef struct _SAMPLE *HSAMPLE;
typedef struct _STREAM *HSTREAM;
typedef struct h3DPOBJECT *H3DSAMPLE;
typedef unsigned int HPROVIDER;
typedef unsigned int HPROENUM;

#define HPROENUM_FIRST 0

// The state of a sample or a stream.
#define SMP_FREE 1
#define SMP_DONE 2
#define SMP_PLAYING 4
#define SMP_STOPPED 8
#define SMP_PLAYINGBUTRELEASED 16

// Where a seek starts, and whether a provider could be opened.
#define AIL_FILE_SEEK_BEGIN 0
#define AIL_FILE_SEEK_CURRENT 1
#define AIL_FILE_SEEK_END 2
#define M3D_NOERR 0

#define DIG_F_MONO_16 1

// The data of a sample.
struct AILSOUNDINFO {
	int format;
	const void *data_ptr;
	unsigned int data_len;
	unsigned int rate;
	int bits;
	int channels;
	unsigned int samples;
	unsigned int block_size;
	const void *initial_ptr;
};

typedef unsigned int (__stdcall *AIL_file_open_callback)(const char *name, unsigned int *handle);
typedef void (__stdcall *AIL_file_close_callback)(unsigned int handle);
typedef int (__stdcall *AIL_file_seek_callback)(unsigned int handle, int offset, unsigned int type);
typedef unsigned int (__stdcall *AIL_file_read_callback)(unsigned int handle, void *buffer, unsigned int size);

#define DXDEC extern "C" __declspec(dllimport)

DXDEC char *__stdcall AIL_set_redist_directory(const char *path);
DXDEC int __stdcall AIL_quick_startup(int digital, int midi, unsigned int rate, int bits, int channels);
DXDEC void __stdcall AIL_quick_handles(HDIGDRIVER *digital, HMDIDRIVER *midi, HDLSDEVICE *dls);
DXDEC char *__stdcall AIL_last_error();
DXDEC void __stdcall AIL_set_file_callbacks(AIL_file_open_callback open, AIL_file_close_callback close,
	AIL_file_seek_callback seek, AIL_file_read_callback read);

DXDEC HSAMPLE __stdcall AIL_allocate_sample_handle(HDIGDRIVER driver);
DXDEC void __stdcall AIL_init_sample(HSAMPLE sample);
DXDEC void __stdcall AIL_set_sample_address(HSAMPLE sample, const void *start, unsigned int size);
DXDEC void __stdcall AIL_set_sample_type(HSAMPLE sample, int format, unsigned int flags);
DXDEC void __stdcall AIL_set_sample_loop_block(HSAMPLE sample, int start, int end);
DXDEC void __stdcall AIL_set_sample_loop_count(HSAMPLE sample, int count);
DXDEC void __stdcall AIL_start_sample(HSAMPLE sample);
DXDEC void __stdcall AIL_stop_sample(HSAMPLE sample);
DXDEC void __stdcall AIL_resume_sample(HSAMPLE sample);
DXDEC void __stdcall AIL_release_sample_handle(HSAMPLE sample);
DXDEC unsigned int __stdcall AIL_sample_status(HSAMPLE sample);
DXDEC void __stdcall AIL_set_sample_playback_rate(HSAMPLE sample, int rate);
DXDEC void __stdcall AIL_set_sample_volume_pan(HSAMPLE sample, float volume, float pan);

DXDEC int __stdcall AIL_enumerate_3D_providers(HPROENUM *next, HPROVIDER *provider, char **name);
DXDEC int __stdcall AIL_open_3D_provider(HPROVIDER provider);
DXDEC void __stdcall AIL_close_3D_provider(HPROVIDER provider);
DXDEC void __stdcall AIL_set_3D_rolloff_factor(HPROVIDER provider, float factor);
DXDEC H3DSAMPLE __stdcall AIL_allocate_3D_sample_handle(HPROVIDER provider);
DXDEC int __stdcall AIL_set_3D_sample_info(H3DSAMPLE sample, const AILSOUNDINFO *info);
DXDEC void __stdcall AIL_set_3D_sample_loop_block(H3DSAMPLE sample, int start, int end);
DXDEC void __stdcall AIL_set_3D_sample_loop_count(H3DSAMPLE sample, unsigned int count);
DXDEC void __stdcall AIL_start_3D_sample(H3DSAMPLE sample);
DXDEC void __stdcall AIL_stop_3D_sample(H3DSAMPLE sample);
DXDEC void __stdcall AIL_resume_3D_sample(H3DSAMPLE sample);
DXDEC void __stdcall AIL_release_3D_sample_handle(H3DSAMPLE sample);
DXDEC unsigned int __stdcall AIL_3D_sample_status(H3DSAMPLE sample);
DXDEC void __stdcall AIL_set_3D_position(H3DSAMPLE sample, float x, float y, float z);
DXDEC void __stdcall AIL_set_3D_sample_distances(H3DSAMPLE sample, float maximum, float minimum);
DXDEC void __stdcall AIL_set_3D_sample_playback_rate(H3DSAMPLE sample, int rate);
DXDEC void __stdcall AIL_set_3D_sample_volume(H3DSAMPLE sample, float volume);

DXDEC HSTREAM __stdcall AIL_open_stream(HDIGDRIVER driver, const char *name, int memory);
DXDEC void __stdcall AIL_close_stream(HSTREAM stream);
DXDEC void __stdcall AIL_start_stream(HSTREAM stream);
DXDEC void __stdcall AIL_pause_stream(HSTREAM stream, int pause);
DXDEC int __stdcall AIL_stream_status(HSTREAM stream);
DXDEC void __stdcall AIL_set_stream_volume_pan(HSTREAM stream, float volume, float pan);

#endif
