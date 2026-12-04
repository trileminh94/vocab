---
name: vocab
description: >
  Record English vocabulary the user is learning into vocab, the spaced-repetition
  reminder app on this machine. Use whenever the user learns, asks about, or
  struggles with an English word or phrase in conversation — add it so the app
  can quiz them later. Also use when the user asks to review, list, or remove
  their saved words. Triggers: new word, vocabulary, từ mới, học tiếng anh,
  what does X mean, remind me of words, vocab.
---

# vocab

`vocab` is a desktop app on this machine that reminds the user of English words
they are learning, with spaced repetition. You feed it words; it does the
reviewing.

## When to add a word

Add a word when, during the conversation, the user:

- asks what an English word or phrase means
- is learning English and just encountered a useful term (technical or general)
- asks you to remember a word for them

Do not add words the user clearly already owns (their own vocabulary choices),
and do not batch-add every difficult word in a text — only ones the user engaged
with. When you add a word, tell the user briefly ("đã thêm vào vocab: X").

## Commands

All commands print JSON on stdout and exit 0 on success, 1 with an error on
stderr. The binary is at `/usr/bin/vocab`.

```sh
# Add a word. --meaning is in the user's language (Vietnamese) unless they ask
# otherwise. --context is a real English sentence showing usage — prefer one
# from the conversation. --source is where they met it (e.g. a doc, a topic).
vocab add --word "trade-off" --meaning "sự đánh đổi" \
  --context "There is no correct solution, only conscious trade-offs." \
  --source "rate limiting"

# See what the user has and what is due for review.
vocab list
vocab due

# Record a review result if the user tells you how a review went.
vocab review "trade-off" --result good    # or: again

# Remove a word (user asked to drop it).
vocab remove "trade-off"
```

The desktop app and its notification reminders pick up new words automatically;
nothing else is needed after `vocab add`.
