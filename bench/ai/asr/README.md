# Speech to text

One set of recordings, one machine, every engine in turn: how fast speech becomes text, and how many words are wrong.

- `FOLDER` holds recordings (`.wav`, `.flac` or `.mp3`), each with its words in a `.txt` file of the same name.
- Vok runs in the process: `--vok MODEL` (`--cpu` for the processor).
- Another engine is a server with the OpenAI address `/v1/audio/transcriptions`: `--servers NAME=URL=MODEL`, with commas between.

```
vok bench run ai/asr --size full --lines asr.lines -- --audio FOLDER --vok nemotron-asr --servers faster-whisper=http://127.0.0.1:8000=large-v3
```

The models differ, so read the speed beside the errors. Start each server on the same accelerator as Vok, and leave the machine to them.
