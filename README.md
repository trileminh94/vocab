# vocab

![vocab quizzing a word](screenshot.png)

Spaced-repetition reminders for the English words you are learning.

Agents you talk to add words as you learn them (`vocab add …`); the app quizzes
you on the words that are due, and a desktop notification brings one back every
30 minutes while you're doing something else.

## Keys

| Key | Action |
|---|---|
| `Space` | Reveal the meaning, then mark it remembered |
| `1` / `2` | Forgot / remembered |
| `L` | Toggle the word library |
| `X` | Remove the selected word (in the library) |
| `R` | Toggle the 30-minute reminder notifications |
| `?` | Shortcut help |
| `Q` | Quit |

## Agent interface

Every command prints JSON and exits 0 or 1, so agents can drive the app without
a display:

```sh
vocab add --word "trade-off" --meaning "sự đánh đổi" \
  --context "There is no correct solution, only conscious trade-offs." \
  --source "rate limiting"
vocab list        # all words, due first
vocab due         # only words due for review
vocab review "trade-off" --result good   # or: again
vocab remove "trade-off"
vocab notify      # send one due word as a desktop notification
vocab skill install   # install the bundled agent skill to ~/.pi/agent/skills/vocab
```

`vocab skill install` teaches your agent when and how to record new words on
its own during conversation.

## Reminders

The package ships a systemd user timer (`vocab-remind.timer`, every 30 minutes)
that runs `vocab notify`. Toggle it from the app with `R`, or by hand:

```sh
systemctl --user enable --now vocab-remind.timer
```

Words live in `~/.local/share/vocab/words.json`.
