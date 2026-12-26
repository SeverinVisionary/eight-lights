# Which Graphs on Eight Vertices Have a Gray Code? Complete proof and programs

Supplement to the paper "Which Graphs on Eight Vertices Have a Gray Code?" by Hanyu Yang.

**Result.** Of the 11,117 connected graphs on eight vertices, exactly four have no Gray code whose consecutive flips are joined by an edge, and exactly nine have no cyclic one.

The paper explains the result and the idea of the proof. This repository has the rest.

## Files

- `proof/gray-proof.pdf`: the complete proof. The LaTeX source is next to it.
- `programs/`: the programs, the data and their description, `programs/README.md`.
- `SHA256SUMS`: checksums of all files. `./check_files.sh` compares them.

## Check the computer part

Run `cd programs && ./verify.sh WORKDIR`. Time: about a quarter of an hour. What each step needs is in `programs/README.md`.

## How this was made

The arguments, the programs and the text were produced by large language models (Claude, by Anthropic), directed by the author, and reviewed by such models. No person has checked the proof. It has not been peer reviewed.

## Licence

Everything in `programs/`: MIT. Everything else: CC BY 4.0. See `LICENSE`.
