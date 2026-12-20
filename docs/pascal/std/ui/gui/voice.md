# Voice messages, sessions and waveforms

Use [Audio](widgets/audio.md) with `Std.Ui.Gui.Audio` as `Au`.
The controls display levels and send edits. Your application supplies the samples, transcript and playback clock.
The image shows both voices without opening an audio device.

![Voice messages, a conversation with a partial transcript and two waveforms](images/voice.png)

## Draw a strip

[View context](README.md#example-context)

```pascal fragment=gui-view
  const Sample: View := View.Audio(
    Au.Scene(
      Id := 'live',
      Content := Au.Item.VoiceWave(Au.Wave(Data := Au.Signal(Levels := [0.2, 0.7, 0.4])))
    )
  );
```

Pass levels oldest first. Use 0 to 1 for amplitudes and -1 for silence.
Leave `Owners` empty for one speaker or supply one `Speaker.You` or `Speaker.Reply` per level.
A live strip scrolls from the right. Set `Clip` to fit a recording.
Set `Progress := Some(0.3)` to fit the clip and enable seeking.
Click, drag or use the arrow keys, Home and End. Commit the fraction from `Event.Seek` in your update.

## Record and play a message

Enable `Mic` on the [chat composer](ai.md). Start a fresh take on `RecordAudio`.
While recording, supply `Recording`, `Levels` and `Seconds`.
Discard the take on `Cancel` (including Escape). On `Voice`, save the levels and duration in seconds.
Use `Item.VoiceNote` with `Mine` for outgoing notes. Commit `Event.Player` to the note's `Player`
when the user toggles playback, seeks or changes speed. Advance the position by elapsed seconds
times speed while playing. Stop at the duration or reset the position to zero.

## Show a conversation

Pass `Item.VoiceSession` a signal and a `VoiceState`. Set `Talking` to the transcript speaker,
`Transcript` to the words already spoken and `Upcoming` to the rest.
Use `Muted := Some(false)` to offer a mute button. Handle `Event.Mute` and `Event.EndCall`
in the scene's `Changed` callback. Set `NoEnd` to hide End or supply `EndNotice` for feedback.
Stop the timer when you leave the page.

[Types](../../../../../src/fpas/std/ui/gui/audio.fpas) ·
[Renderer](../../../../../src/fpas/std/ui/gui/audio/voice.fpas) ·
[Native checks](../../../../../tests/native/gui/audiochecks.fpas)
