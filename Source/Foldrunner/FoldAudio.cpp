#include "FoldPlay.h"
#include "Sound/SoundWaveProcedural.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void FSoundMix::Load()
{
    const FString Folder=FPaths::ProjectContentDir()/TEXT("Folio/Audio/");
    auto Pcm=[&](TArray<int16>& To,FString Name)
    {
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*(Folder+Name)) || Bytes.Num()<4)
        {
            UE_LOG(LogTemp,Warning,TEXT("FOLD missing audio %s"),*Name);
            return;
        }
        To.SetNumUninitialized(Bytes.Num()/2);
        FMemory::Memcpy(To.GetData(),Bytes.GetData(),To.Num()*sizeof(int16));
    };
    Pcm(Title,TEXT("Drift.stereo"));
    Pcm(Song,TEXT("Flight.stereo"));
    Pcm(DragonSong,TEXT("Unbound.stereo"));
    Pcm(DuetSong,TEXT("Together.stereo"));
    const TCHAR* const Names[] = {
        TEXT("tap"), TEXT("go"), TEXT("step"), TEXT("jump"), TEXT("slide"), TEXT("slam"),
        TEXT("land"), TEXT("dash"), TEXT("fold"), TEXT("invalid"), TEXT("boost"), TEXT("spring"),
        TEXT("bird"), TEXT("ring"), TEXT("glass"), TEXT("perfect"), TEXT("hit"), TEXT("rewind"),
        TEXT("save"), TEXT("ready"), TEXT("flight"), TEXT("gate"), TEXT("win"), TEXT("out"), TEXT("steer"),
        TEXT("roar"), TEXT("mirror"), TEXT("phoenix"), TEXT("chain"), TEXT("unseal")
    };
    static_assert(UE_ARRAY_COUNT(Names)==int(EFx::Count));
    for(int32 I=0;I<int(EFx::Count);++I) Pcm(Clips[I],FString(Names[I])+TEXT(".pcm"));
    Output.Reserve(12800);
    Voices.Reserve(32);
    UE_LOG(LogTemp,Display,TEXT("FOLD AUDIO 48kHz. Theme %d, Run %d, FX %d"),Title.Num(),Song.Num(),int(EFx::Count));
}
void FSoundMix::Play(EFx Id,float Level,float Pitch,float Pan)
{
    if(!Clips[int(Id)].Num() || Effects<=0.f) return;
    if(Voices.Num()>=32) Voices.RemoveAt(0,1,EAllowShrinking::No);
    Pan=FMath::Clamp(Pan,-1.f,1.f);
    const float G=Level*Effects*.77f;
    Voices.Add({int(Id),0.f,Pitch,G*FMath::Sqrt(1.f-Pan),G*FMath::Sqrt(1.f+Pan)});
}
void FSoundMix::Send(USoundWaveProcedural* Stream,bool Game,bool Dim,float Slow)
{
    if(!Stream && !FramesToWrite) return;
    const int32 Need=FramesToWrite?FramesToWrite:FMath::Clamp(2880-Stream->GetAvailableAudioByteCount()/4,0,2880);
    if(!Need) return;
    Output.SetNumUninitialized(Need*2,EAllowShrinking::No);
    const auto& RunTheme=DuetTrack && DuetSong.Num()>1?DuetSong:DragonTrack && DragonSong.Num()>1?DragonSong:Song;
    // The beat map advances in blocks of 400 stereo frames per simulation tick.
    // Re-align on resume, focus changes and sustained frame hitches. The
    // offset accounts for the short lookahead already queued to UE audio.
    if(DuetTrack && DuetSample>=0 && Game && !Dim && !FramesToWrite && RunTheme.Num()>2)
    {
        const int32 Ahead=Stream?Stream->GetAvailableAudioByteCount()/4:0;
        const int32 Head=2*((DuetSample+Ahead)%(RunTheme.Num()/2));
        if(FMath::Abs(Head-SongCursor)>7680)
        {
            SongCursor=Head;
            Gain=0.f;
        }
    }
    const float Desired=Game?1.f:0.f;
    for(int32 I=0;I<Need;++I)
    {
        float L=0.f,R=0.f;
        Gain+=(Music*(Dim?.34f:.91f)-Gain)*.0007f;
        PlayMix+=FMath::Clamp(Desired-PlayMix,-.000044f,.000044f);
        if(Title.Num()>1 && PlayMix<1.f)
        {
            L=Title[IntroCursor]*(1.f-PlayMix);
            R=Title[IntroCursor+1]*(1.f-PlayMix);
            IntroCursor=(IntroCursor+2)%Title.Num();
        }
        if(RunTheme.Num()>1 && PlayMix>0.f)
        {
            L+=RunTheme[SongCursor]*PlayMix;
            R+=RunTheme[SongCursor+1]*PlayMix;
            SongCursor=(SongCursor+2)%RunTheme.Num();
        }
        LowPass+=(Slow-LowPass)*.002f;
        const float Filter=1.f-.944f*LowPass;
        SmoothedL+=(L-SmoothedL)*Filter;
        SmoothedR+=(R-SmoothedR)*Filter;
        L=SmoothedL*Gain;R=SmoothedR*Gain;
        const float MusicL=L, MusicR=R;
        for(int32 J=Voices.Num()-1;J>=0;--J)
        {
            FVoice& V=Voices[J];
            const TArray<int16>& Source=Clips[V.Index];
            const int32 K=int32(V.Head);
            if(K+1>=Source.Num()) { Voices.RemoveAtSwap(J,1,EAllowShrinking::No);continue; }
            const float S=Source[K]+(Source[K+1]-Source[K])*(V.Head-K);
            L+=S*V.Left; R+=S*V.Right; V.Head+=V.Rate;
        }
        auto Limit=[](float X)->int16
        {
            float W=FMath::Abs(X);
            if(W<=23100.f) return int16(X);
            float A=W-23100.f;
            return int16(FMath::Sign(X)*(23100.f+9450.f*A/(9450.f+A)));
        };
        if(FramesToWrite)
        {
            PrintedFX.Add(Limit(L-MusicL));PrintedFX.Add(Limit(R-MusicR));
        }
        Output[2*I]=Limit(L); Output[2*I+1]=Limit(R);
    }
    if(FramesToWrite) PrintedWave.Append(reinterpret_cast<const uint8*>(Output.GetData()),Need*4);
    else Stream->QueueAudio(reinterpret_cast<const uint8*>(Output.GetData()),Need*4);
}