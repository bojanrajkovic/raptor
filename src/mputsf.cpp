#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "SDL.h"
#define TSF_IMPLEMENTATION
#include "tsf.h"

#include "musapi.h"
#include "prefapi.h"
#ifdef __IPHONEOS__
#include "fx.h"
#endif //__IPHONEOS__

static tsf* g_TinySoundFont;

/***************************************************************************
AudioCallback() -
 ***************************************************************************/
void 
AudioCallback(
    void* data, 
    uint8_t* stream, 
    int len
)
{
    int SampleCount = (len / (2 * sizeof(short))); //2 output channels
    
    tsf_render_short(g_TinySoundFont, (short*)stream, SampleCount, 0);
}

/***************************************************************************
TSF_Init() -
 ***************************************************************************/
int 
TSF_Init(
    int option
)
{
    SDL_AudioSpec OutputAudioSpec;
    OutputAudioSpec.freq = 44100;
    OutputAudioSpec.format = AUDIO_S16SYS;
    OutputAudioSpec.channels = 2;
    OutputAudioSpec.samples = 512;
    OutputAudioSpec.callback = AudioCallback;
    
    char fn[128];
    INI_GetPreference("Setup", "SoundFont", fn, 127, "SoundFont.sf2");

    // Load the SoundFont from a file
    g_TinySoundFont = tsf_load_filename(fn);
    
    if (!g_TinySoundFont)
    {
        char errmsg[255];
        fprintf(stderr, "Could not load %s\n", fn);
        sprintf(errmsg,"Could not load %s\n", fn);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,
            "Raptor", errmsg, NULL);
        EXIT_Error("Could not load SoundFont.");
        return 0;
    }
    
    // Set the SoundFont rendering output mode
#ifdef __IPHONEOS__
    // SDL opens only one audio output device on iOS, and the sound effects
    // already use it. TSF_Mix adds the music to the effects' stream instead,
    // so TinySoundFont renders at that stream's sample rate.
    tsf_set_output(g_TinySoundFont, TSF_STEREO_INTERLEAVED, fx_freq, 0.0f);
    return 1;
#endif //__IPHONEOS__

    tsf_set_output(g_TinySoundFont, TSF_STEREO_INTERLEAVED, OutputAudioSpec.freq, 0.0f);


    // Request the desired audio output format
    if (SDL_OpenAudio(&OutputAudioSpec, NULL) < 0)
    {
        fprintf(stderr, "Could not open the audio hardware or the desired audio output format\n");
        EXIT_Error("Could not open the audio hardware or the desired audio output format.");
        return 0;
    }
    
    return 1;
}

/***************************************************************************
TSF_DeInit() -
 ***************************************************************************/
void 
TSF_DeInit(
    void
) 
{
    tsf_close(g_TinySoundFont);
}

/***************************************************************************
MPU_MapChannel() -
 ***************************************************************************/
static unsigned int 
MPU_MapChannel(
    unsigned chan
)
{
    if (chan < 9)
        return chan;
    
    if (chan == 15)
        return 9;
    
    return chan +1;
}

/***************************************************************************
KeyOffEvent() -
 ***************************************************************************/
static void 
KeyOffEvent(
    unsigned int chan, 
    unsigned int key
)
{
    tsf_channel_note_off(g_TinySoundFont, MPU_MapChannel(chan), key);
}

/***************************************************************************
KeyOnEvent() -
 ***************************************************************************/
static void 
KeyOnEvent(
    int chan, 
    unsigned int key, 
    unsigned int volume
) 
{
    float velocity = (float)volume; 
    velocity /= 127;
  
    tsf_channel_note_on(g_TinySoundFont, MPU_MapChannel(chan), key, velocity);
}

/***************************************************************************
PitchBendEvent() -
 ***************************************************************************/
static void 
PitchBendEvent(
    unsigned int chan, 
    int bend
) 
{
    tsf_channel_set_pitchwheel(g_TinySoundFont, MPU_MapChannel(chan), bend);
}

/***************************************************************************
ProgramEvent() -
 ***************************************************************************/
static void 
ProgramEvent(
    unsigned int chan, 
    unsigned int param
)
{
    tsf_channel_set_presetnumber(g_TinySoundFont, MPU_MapChannel(chan), param, MPU_MapChannel(chan) == 9);
}

/***************************************************************************
AllNotesOffEvent() -
 ***************************************************************************/
static void 
AllNotesOffEvent(
    unsigned int chan, 
    unsigned int param
)
{
    tsf_note_off_all(g_TinySoundFont);
}

/***************************************************************************
SetChannelVolume() -
 ***************************************************************************/
static void 
SetChannelVolume(
    unsigned int chan, 
    unsigned int param
)
{
    float volume = (float)param;
    volume /= 127;
   
    tsf_channel_set_volume(g_TinySoundFont, MPU_MapChannel(chan), volume);
}

/***************************************************************************
SetChannelPan() -
 ***************************************************************************/
static void 
SetChannelPan(
    unsigned int chan, 
    unsigned int param
)
{

    float pan = (float)param;
    pan /= 127;
   
    tsf_channel_set_pan(g_TinySoundFont, MPU_MapChannel(chan), pan);
}

/***************************************************************************
ControllerEvent() -
 ***************************************************************************/
static void 
ControllerEvent(
    unsigned int chan, 
    unsigned int controller, 
    unsigned int param
)
{
    static int event_map[] = {          
      0, 0, 1, 7, 10, 11, 91, 93, 64, 67, 120, 123, -1, -1, 121, -1
    };
   
    tsf_channel_midi_control(g_TinySoundFont, MPU_MapChannel(chan), event_map[controller], param);
    SDL_PauseAudio(0);
}

#ifdef __IPHONEOS__
/***************************************************************************
TSF_Mix() - Adds the music to the sound effects' stream
 ***************************************************************************/
static void
TSF_Mix(
    int16_t* stream,
    int len
)
{
    // MUS_Mix calls this function once per sample, and tsf_render_short sets
    // up every voice's pitch and filter each time it's called. So render a
    // block of samples and return them one at a time. Rendering in blocks
    // delays a note's start by up to 1.5 ms.
    static int16_t block[64 * 2];
    static int pos = 64;

    for (int i = 0; i < len; i++)
    {
        if (pos == 64)
        {
            tsf_render_short(g_TinySoundFont, block, 64, 0);
            pos = 0;
        }

        // FX_Fill zeroes the stream and calls MUS_Mix before the other
        // mixers, so the stream contains only zeros here.
        stream[i * 2] = block[pos * 2];
        stream[i * 2 + 1] = block[pos * 2 + 1];
        pos++;
    }
}
#endif //__IPHONEOS__

musdevice_t mus_device_tsf = {
    TSF_Init,
    TSF_DeInit,
#ifdef __IPHONEOS__
    TSF_Mix,
#else
    NULL,
#endif //__IPHONEOS__

    KeyOffEvent,
    KeyOnEvent,
    ControllerEvent,
    PitchBendEvent,
    ProgramEvent,
    AllNotesOffEvent,
};