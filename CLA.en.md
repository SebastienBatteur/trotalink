# Individual Contributor License Agreement (CLA) — Trotalink

**English translation, for information only.** The French text, [CLA.md](CLA.md), is the only
binding version: in case of any difference, the French text prevails (article 10).

Version 1.0 of 15 December 2026.

> [!IMPORTANT]
> **This text is not legal advice.** It was written for the project without the help of a lawyer
> and must be reviewed by a lawyer before any commercial use.

## Why this agreement

Trotalink is published under the **GNU Affero General Public License v3.0 or later**
(`AGPL-3.0-or-later`, file [LICENSE](LICENSE)), and will remain so. The Maintainer nevertheless
wishes to keep the option of also distributing the project under other terms, for example in a box
sold with software under another licence, including a non-free one. Without an agreement this would
not be possible for code written by others: each contributor remains the sole owner of their rights
and has only granted the AGPL.

This agreement therefore asks each contributor for a **broad licence**, not an assignment:

- **you remain the owner** of the copyright in your contribution and may use it elsewhere as you
  wish;
- you allow the Maintainer to also distribute it under another licence, free, commercial or
  proprietary (article 2.3);
- in return, the Maintainer undertakes to **also publish its source code under the free licence**
  of the project in force at the time of your contribution (AGPL-3.0-or-later today).

**Model.** Structure and spirit follow the **Harmony Agreements** (version 1.0, individual agreement
"HA-CLA-I", *licence* variant rather than assignment, "any licence" outbound option, which requires
the project licence to be kept as well; the outbound licences are listed here for Belgian law). The
patent licence and its litigation termination clause follow the **Apache Individual Contributor
License Agreement** (ICLA v2.0). The French text is an original drafting inspired by these models,
not an official translation of them. Harmony Agreements: harmonyagreements.org, texts under Creative
Commons Attribution 3.0; Apache ICLA: apache.org/licenses/icla.pdf.

## What is covered, and what is not

| Contribution | Terms |
|---|---|
| Code (firmware, relay, Connect IQ data field, tools, tests, the box's web page), build scripts, project documentation, schematics and box design files | **This agreement** + AGPL-3.0-or-later |
| Hardware **test reports**: files in `docs/essais/`, the GitHub test form, and test statuses and notes only added to `docs/compat-data.js` | **Not covered**: dedicated to the public domain, **CC0 1.0** (see [CONTRIBUTING.md](CONTRIBUTING.md)) |
| Data taken from Decathlon's `domyos-developers` repository in `docs/compat-data.js` | Remain under **CC-BY-4.0** (Decathlon): neither this agreement nor CC0 applies |
| Third-party software (ESP-IDF, NimBLE, cJSON…) | Their own licences (see [NOTICE.md](NOTICE.md)); do not submit third-party code as your own (article 5) |

## Agreement

### 1. Definitions

- **"Maintainer"**: Sebastien Batteur, natural person, contact: contact@trotalink.com, who publishes
  and manages the Trotalink project,
  and any person to whom it transfers the management of the project and the rights under this
  agreement (article 7). The Maintainer is also the rights holder named in [NOTICE.md](NOTICE.md).
- **"You"**: the natural person who accepts this agreement for their own contributions. A person who
  contributes as part of their employment or on behalf of a company must also have the corporate
  agreement signed (see below).
- **"Contribution"**: any work or part of a work (code, documentation, image, design file…) that You
  submit to the Maintainer for inclusion in the project, in particular through a pull request or a
  patch, after You have accepted this agreement. Code proposed in an issue or a message is only
  taken over if its author has accepted this agreement; otherwise the Maintainer writes it
  differently. Anything You clearly mark as "not a contribution", and the test reports defined
  above, are not Contributions.
- **"Project"**: Trotalink and any derivative work, version or product of the Maintainer that
  includes all or part of a Contribution.
- **"Submission Date"**: the date on which You submit a Contribution.

### 2. Copyright licence

2.1. You retain all your rights in your Contributions. Nothing in this agreement is an assignment.

2.2. You grant the Maintainer, for each Contribution, a **worldwide, non-exclusive, free of charge
(without remuneration), irrevocable licence for the full term of copyright**, with the right to grant
sublicences through multiple tiers. It covers the following modes of exploitation, by any process
**known on the Submission Date**:

a) **reproduction** of the Contribution, in whole or in part, in source or executable form, on any
   medium known on that date (memory of a device, disk, server, download, paper);

b) **adaptation**: modification, correction, translation, porting to other hardware, combination
   with other works and creation of derivative works;

c) **distribution** of copies, sale, rental and lending, in particular as firmware embedded in a
   device that is sold or rented (Trotalink box or a product replacing it), as an application
   (phone, computer, watch) or as an update file;

d) **communication to the public** and making available online, including as an online service or
   a web page served by a device;

e) **granting licences** on the Contribution and the Project to third parties, under the terms of
   article 2.3.

Each of these modes may be exercised commercially or not, for the Contribution alone or within the
Project.

2.3. **Outbound licence.** On the basis of the licence in article 2.2, the Maintainer may distribute
the Contribution and the Project under one or more of the following licences:

a) a free licence, copyleft (GPL, LGPL, AGPL…) or permissive (MIT, BSD, Apache…);

b) a **commercial or proprietary** licence, paid or not, which may prohibit the licensee from
   accessing, modifying or redistributing the source code, for example the end-user licence of the
   software of a box that is sold.

In return, and for as long as the Maintainer distributes a version of the Project that contains the
Contribution, it undertakes to **publish the corresponding source code free of charge** for that
Contribution, as included in the Project, under the free licence(s) used by the Project on the
Submission Date (AGPL-3.0-or-later today), in a publicly accessible place (for example the Project
repository).

2.4. This licence does not prevent You or third parties from using the Contribution under the free
licence of the Project.

### 3. Patent licence

3.1. You grant the Maintainer and the recipients of the Project a **worldwide, non-exclusive, free
of charge and irrevocable** (except as stated in article 3.2) patent licence to make, have made, use,
sell, offer for sale, import and otherwise transfer the Project, limited to those patent claims
licensable by You that are necessarily infringed by your Contribution alone or by its combination
with the Project to which You submitted it.

3.2. If any person institutes patent infringement litigation (including a cross-claim or
counterclaim) alleging that your Contribution, or the Project that includes it, infringes a patent,
any patent licences granted to that person for that Contribution terminate as of the date such
litigation is filed.

### 4. Moral rights

4.1. Your moral rights (attribution, integrity) remain yours. This article is not a global waiver:
it only covers the specific points below.

4.2. **Integrity.** You will not object to the modifications, adaptations, corrections and
combinations of the Contribution described in article 2.2 b), unless they harm your honour or
reputation.

4.3. **Attribution.** You agree that your name appears in the history of the Project repository and
in its authors or legal notice files, and not on every copy, screen or product containing the
Contribution. You may at any time ask for your name to be removed from those files (anonymous or
pseudonymous contribution).

### 5. Your representations

You represent that:

a) You are of legal age and capable of entering into this agreement, or your legal representative
accepts it on your behalf;

b) each Contribution is your original creation, or You have the right to submit it under this
agreement;

c) if your employer or a client has rights in what You create (employment or service contract), it
has authorised You to submit the Contribution under this agreement, or it has signed the corporate
agreement;

d) any part that is not your own is identified in the Contribution, with its origin, author and
licence, and You do not present any of it as your own; code written with a generation tool (an AI
assistant, for example) is allowed, provided that You have reviewed it and can make the
representations of this article about it;

e) to your knowledge, the Contribution does not infringe the rights of any third party.

You will inform the Maintainer if any of these representations becomes inaccurate.

### 6. No warranty and no obligation

6.1. Except for article 5, You provide your Contributions **"as is", without warranty** of any
kind, express or implied, including of quality, fitness for a purpose or safety.

6.2. The Maintainer has no obligation to use a Contribution. It remains free to refuse, modify or
remove it.

6.3. To the extent permitted by law, neither party is liable to the other for indirect damages
arising from this agreement.

### 7. Transfer

The Maintainer may transfer this agreement and the rights arising from it to a person or company
taking over the management of the Project (for example a company set up to market it), provided that
it also takes over the undertaking in article 2.3. It informs contributors in the Project repository.

### 8. Acceptance, duration, evidence

8.1. You accept this agreement in writing, in the description of the pull request, by ticking the
box "J'accepte l'accord de contribution (CLA) Trotalink v1.0" ("I accept the Trotalink
contributor agreement (CLA) v1.0") **and** giving your **full name** on the line provided
("Nom complet : …", "Full name: …"). If the template does not appear, write: "J'accepte l'accord de
contribution (CLA) Trotalink v1.0. Nom complet : …". Your GitHub account and the date of the
request complete this acceptance. It applies to this Contribution and to all your subsequent
Contributions to the Project, until You withdraw it.

8.2. You may withdraw it for the future at any time, in writing (issue or message to the
Maintainer). Withdrawal does not affect Contributions already submitted.

8.3. A new version of this agreement only applies to Contributions submitted after You have
accepted it. Each version has a number and a date (at the top of this text), and all versions
remain readable in the repository history.

8.4. **Evidence.** The Maintainer records each acceptance in the register
[CLA-signataires.md](CLA-signataires.md) of the repository (full name, GitHub account, version of
the agreement, date, link to the pull request) and keeps a copy outside GitHub. This register, the
pull request, its history and signed commits (`Signed-off-by` with your name) serve as written
evidence of acceptance and of the Submission Date.

8.5. **Personal data.** The data in article 8.4 are processed by the Maintainer to prove the rights
granted by this agreement (legitimate interest, GDPR art. 6(1)(f)), kept for the term of copyright
in your Contributions, and published in the repository. You may access them and ask for their
correction through an issue or a message to the Maintainer; they can only be erased if your
Contributions are removed from the Project. Controller: the Maintainer.

### 9. Governing law

This agreement is governed by Belgian law. Disputes: courts of the judicial district of Brussels.
If a clause is held void or unenforceable, the rest of the agreement continues to apply, and the
clause is replaced by the valid clause closest to it.

### 10. Language

This English translation is provided for information. **In case of any difference, the French
text ([CLA.md](CLA.md)) prevails.**

## Corporate agreement (CCLA)

If you contribute as part of your employment or for a company, that company usually owns the rights
in your work: your own acceptance is not enough. Ask the Maintainer for the corporate agreement
through an issue, before the pull request. It will use the same terms, modelled on the Harmony
Agreements corporate agreement (HA-CLA-E) and the Apache CCLA, signed by an authorised person and
listing the employees authorised to contribute. **It has not been drafted yet**: it will be on the
first request, with the help of a lawyer.
