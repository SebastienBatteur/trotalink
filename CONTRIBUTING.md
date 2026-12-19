# Contributing to Trotalink

**English** · [Français](CONTRIBUTING.fr.md)

Thank you for your interest! All help is welcome: tests on other treadmills or watches, fixes,
translations, documentation.

Please read the [code of conduct](CODE_OF_CONDUCT.md) first. The project is maintained by
volunteers, on a best-effort basis, when time allows: there is no guaranteed support or response time.

## Licence of your contributions

Trotalink is distributed under the **GNU Affero General Public License v3.0 or later**
(`AGPL-3.0-or-later`, [LICENSE](LICENSE) file). By proposing a contribution, you agree that it will
be published under that same licence.

### Code and documentation: contributor licence agreement (CLA)

Every code or documentation contribution requires accepting the **contributor agreement**
[CLA.md](CLA.md) (version 1.0, based on the Harmony Agreements, patent licence taken from the Apache
ICLA). In short:

- you **keep** your copyright;
- you grant the maintainer a broad licence, which allows the project to be distributed under another
  licence as well, **including a commercial or proprietary one** (for example in a box for sale);
- in return, the source code of your contribution always remains published under the project's free
  licence in force when you proposed it (AGPL-3.0-or-later today).

The agreement is governed by Belgian law (courts of Brussels); the French text is authoritative, and
an English translation is provided for information ([CLA.en.md](CLA.en.md)).

To accept it, in the pull request:

- tick the box “J'accepte l'accord de contribution (CLA) Trotalink v1.0” of the template **and** fill
  in the line “Nom complet : …” (your full name);
- or, if the template does not appear, write exactly: “J'accepte l'accord de contribution (CLA)
  Trotalink v1.0. Nom complet : …”. (The CI looks for this French sentence.)

Accepting once covers all your later contributions. Code proposed in an issue is only used if its
author has accepted the CLA. Code written with an AI assistant is accepted if you have reviewed it and
can answer for it as your own (article 5 d of the CLA). A contributor who is a minor needs the consent
of their legal representative (article 5 a). If you contribute on behalf of your employer or a company,
open an issue first: a **company agreement** signed by it is required (see the end of
[CLA.md](CLA.md)).

The CI checks the box and the name (`.github/workflows/cla.yml`, without any secret or external
service: it only reads the description of the request). When your first contribution is merged, the
maintainer adds you to the register [CLA-signataires.md](CLA-signataires.md) (full name, GitHub
account, version, date, link) and also keeps a copy of it outside GitHub.

**Personal data.** This information is only used to prove the rights granted by the agreement
(legitimate interest, GDPR), is public in the repository and is kept for the duration of the copyright.
To access it or have it corrected: an issue or a message to the maintainer (article 8.5 of
[CLA.md](CLA.md)).

Tools such as CLA Assistant were not chosen: the online version (cla-assistant.io) is an external
service, and the “Lite” version is a third-party action that must be able to write to the repository
(`pull_request_target`) to record the signatures.

> These texts are not legal advice and must be reviewed by a lawyer before any commercial use.

### Test reports: public domain (CC0), no CLA

Hardware **test reports** (`docs/essais/` folder, GitHub test form, and the statuses and test notes
added to `docs/compat-data.js`) are **not covered by the CLA**. By proposing them, you release them
into the **public domain** under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/):
anyone can reuse them without conditions. So do not include anything you do not want to see reused (no
personal data). The data taken from Decathlon's `domyos-developers` repository in
`docs/compat-data.js` remains under **CC-BY-4.0** (attribution to Decathlon).

### Signing off commits

Also sign off each commit (Developer Certificate of Origin, https://developercertificate.org):

```
git commit -s -m "..."
```

Use your real name (the same as in the CLA acceptance). The `Signed-off-by: Name <address>` line
certifies that you have the right to propose this code under this licence. New source files start with:

```c
// SPDX-License-Identifier: AGPL-3.0-or-later
```

## Project rules

- **Safety first.** The rules in the “Sécurité” section of [CLAUDE.md](CLAUDE.md) (in French) are not
  negotiable: speed cap, 5 s warning before any increase of 0.5 km/h or more, no belt start without an
  explicit action, the firmware never fights the console. A contribution that weakens them will be
  refused.
- **Tested on the hardware.** State in the pull request what was checked on a real treadmill (model)
  and a real watch, and what was not.
- **PC tests.** Pure logic goes into `components/` with tests in `test/`; `pio test -e native` must
  pass (the CI checks it).
- **No secrets or personal data in the repository**: Wi-Fi passwords (`wifi_config.h` is ignored by
  git), `release_config.h`, Garmin developer keys (`.der`), QR codes (`qr/`), binaries (`.prg`,
  `bin/`), network names, addresses, serial numbers.
- **Generic project**: nothing specific to a single household or installation (network, address,
  personal settings); whatever varies goes into the settings of the page.
- **Up-to-date documentation**: if the behaviour changes, update `README.md` and `README.fr.md`, the
  manual (`docs/`, published on https://trotalink.com) and `CLAUDE.md` (design and verified facts).
- Comments, messages and the source texts of the pages are in French, like the rest of the code. If you
  do not write French, propose your change in English: it will be translated during the review.

## Translations

French is the only source; the other languages are generated from dictionaries. To fix a translation,
edit `traductions/<language>/page.json` (page of the box), `messages.json` (messages from the boards) or
`site.json` (website): each entry is `"French text": "translation"`. Then:

```
python tools/langues.py site
python tools/langues.py verifier
```

The second command lists missing or outdated texts, and checks that the numbers and tags are the same as
in French. Do not edit `docs/en/`, `docs/nl/` and `docs/de/` by hand: they are generated. Safety warnings
must remain as strong as the original. Reviews by **native Dutch and German speakers** are particularly
welcome.

## Proposing a change

1. Open an *issue* first for an important change, so it can be discussed.
2. Create a branch, make small signed-off commits.
3. Open a pull request describing the purpose, the tests done and the risks. The default template
   contains the CLA box.

## Confirming or disproving new hardware

Have you tried another FTMS treadmill or another Garmin watch, whether it works or not? Edit
`docs/compat-data.js` (status `ok`, `ko` or `tbc` for each function, with notes) and open a pull request
with the “Matériel” template (add `?template=materiel.md` to the address used to create the request). If
the request only contains test results, tick the “résultats d'essai seulement, sans code” box (CC0, no
CLA); if it also changes code, tick the CLA box as well. The
[Compatibility](https://trotalink.com/en/compatibility.html) page lists every treadmill and watch
function that Trotalink uses. The list of watches and of their Connect IQ APIs is generated from the SDK:
`python tools\ciq_compat.py` (do not edit `docs/compat-montres.js` by hand).

With the box's “Hardware test” assistant, the JSON report is submitted through the
[Submit a test](https://trotalink.com/en/submit.html) page (“Essai du matériel” issue form): the action
`.github/workflows/essai.yml` checks it against `docs/essais/schema.json` and comments on the issue,
without writing anything to the repository. A maintainer reviews it and then sets the `essai-accepte`
label (write permission checked by the action): the action checks again, writes the records in
`docs/essais/tapis/` and `docs/essais/montres/` and opens the pull request. Editing the issue afterwards
removes the label (new review). After the merge, `compat.yml` regenerates `docs/compat-essais.js`. These
reports are in the public domain (CC0 1.0, `docs/essais/LICENSE`). Tests without hardware:
`python tools/essai_rapport.py tester` and `python tools/build_compat.py --tester` (and
`docs/deposer.html?test` in the browser, same examples).

## Reporting a problem

Open an *issue*, in English or French, with: firmware version (Settings → Maintenance on the page),
treadmill and watch models, what you expected, what happened, and the log from the page if possible. Remove
personal data from the log first (Wi-Fi network names, addresses). For a security vulnerability, see
[SECURITY.md](SECURITY.md) (no public issue).

## Conduct

See the [code of conduct](CODE_OF_CONDUCT.md) (Contributor Covenant 2.1).
