// SPDX-License-Identifier: AGPL-3.0-or-later
// Vérification des rapports d'essai (docs/essais/schema.json) et calcul des fiches, pour la page
// « Déposer un essai ». Même logique, mêmes messages que tools/essai_rapport.py (action GitHub) :
// toute modification doit être faite des deux côtés, et les exemples de docs/essais/exemples/
// (deposer.html?test et « python tools/essai_rapport.py tester ») doivent rester d'accord.
(function () {
  'use strict';

  function typeOk(v, t) {
    switch (t) {
      case 'null': return v === null;
      case 'string': return typeof v === 'string';
      case 'number': return typeof v === 'number' && isFinite(v);
      case 'integer': return typeof v === 'number' && Number.isInteger(v);
      case 'boolean': return typeof v === 'boolean';
      case 'object': return v !== null && typeof v === 'object' && !Array.isArray(v);
      case 'array': return Array.isArray(v);
    }
    return false;
  }
  var json = function (v) { return JSON.stringify(v); };
  var longueur = function (s) { return Array.from(s).length; };   // en caractères, comme Python
  function cherche(motif, s) { return new RegExp(motif).test(s); }

  function valider(v, sch, chemin, err) {
    var t = sch.type;
    if (t !== undefined) {
      var types = Array.isArray(t) ? t : [t];
      if (!types.some(function (x) { return typeOk(v, x); })) { err.push(chemin + ' : type attendu ' + types.join(' ou ')); return; }
    }
    if ('const' in sch && json(v) !== json(sch['const'])) err.push(chemin + ' : valeur attendue ' + json(sch['const']));
    if (sch['enum'] && !sch['enum'].some(function (x) { return json(x) === json(v); })) err.push(chemin + ' : valeur non permise ' + json(v));
    if (typeof v === 'string') {
      var n = longueur(v);
      if ('minLength' in sch && n < sch.minLength) err.push(chemin + ' : trop court (' + sch.minLength + ' caractère(s) au moins)');
      if ('maxLength' in sch && n > sch.maxLength) err.push(chemin + ' : trop long (' + sch.maxLength + ' caractères au plus)');
      if ('pattern' in sch && !cherche(sch.pattern, v)) err.push(chemin + ' : format non valide');
    }
    if (typeOk(v, 'number')) {
      if ('minimum' in sch && v < sch.minimum) err.push(chemin + ' : inférieur à ' + sch.minimum);
      if ('maximum' in sch && v > sch.maximum) err.push(chemin + ' : supérieur à ' + sch.maximum);
    }
    if (typeOk(v, 'object')) {
      var props = sch.properties || {};
      (sch.required || []).forEach(function (k) {
        if (!Object.prototype.hasOwnProperty.call(v, k)) err.push(chemin + ' : champ obligatoire manquant « ' + k + ' »');
      });
      Object.keys(v).forEach(function (k) {
        if (Object.prototype.hasOwnProperty.call(props, k)) valider(v[k], props[k], chemin + '.' + k, err);
        else if (sch.additionalProperties === false) err.push(chemin + ' : champ non permis « ' + k + ' »');
      });
    }
    if (Array.isArray(v)) {
      if ('minItems' in sch && v.length < sch.minItems) err.push(chemin + ' : ' + sch.minItems + ' élément(s) au moins');
      if ('maxItems' in sch && v.length > sch.maxItems) err.push(chemin + ' : ' + sch.maxItems + ' éléments au plus');
      if (sch.items) v.forEach(function (x, i) { valider(x, sch.items, chemin + '[' + i + ']', err); });
      var u = sch['x-uniques'];
      if (u) {
        var vus = {};
        v.forEach(function (x, i) {
          if (typeOk(x, 'object') && typeof x[u] === 'string') {
            if (vus[x[u]]) err.push(chemin + '[' + i + '].' + u + ' : « ' + x[u] + ' » en double');
            vus[x[u]] = true;
          }
        });
      }
    }
  }

  function chaines(v, chemin, out) {
    if (typeof v === 'string') out.push([chemin, v]);
    else if (typeOk(v, 'object')) Object.keys(v).forEach(function (k) { out.push([chemin + ' (nom de champ)', k]); chaines(v[k], chemin + '.' + k, out); });
    else if (Array.isArray(v)) v.forEach(function (x, i) { chaines(x, chemin + '[' + i + ']', out); });
    return out;
  }

  // Numéro de pièce -> identifiant Connect IQ (window.TL_MONTRES, docs/compat-montres.js).
  function piecesCiq() {
    var out = {};
    ((window.TL_MONTRES || {}).devices || []).forEach(function (d) {
      (d.pieces || []).forEach(function (p) { if (!(p in out)) out[p] = d.id; });
    });
    return out;
  }

  // Renvoie {rapport, erreurs} ; rapport (complété : ciq d'après la pièce) seulement s'il est valide.
  function verifier(texte, schema, pieces) {
    pieces = pieces || piecesCiq();
    var taille = new TextEncoder().encode(texte).length;
    if (taille > (schema['x-tailleMax'] || Infinity))
      return { rapport: null, erreurs: ['rapport trop gros : ' + taille + ' octets (' + schema['x-tailleMax'] + ' au plus)'] };
    var r;
    try { r = JSON.parse(texte); } catch (e) { return { rapport: null, erreurs: ['JSON illisible : ' + e.message] }; }
    var err = [];
    valider(r, schema, 'rapport', err);
    chaines(r, 'rapport', []).forEach(function (c) {
      (schema['x-interdit'] || []).forEach(function (it) { if (cherche(it.motif, c[1])) err.push(c[0] + ' : ' + it.message); });
    });
    if (typeOk(r, 'object')) {
      var cles = schema['x-auMoinsUn'] || [];
      if (cles.length && cles.every(function (k) { return r[k] === null || r[k] === undefined; }))
        err.push('rapport : il faut au moins ' + cles.map(function (k) { return '« ' + k + ' »'; }).join(' ou '));
      var rep = schema['x-repartition'] || {};
      (Array.isArray(r.tests) ? r.tests : []).forEach(function (t, i) {
        if (!typeOk(t, 'object')) return;
        Object.keys(rep).forEach(function (cote) {
          if (rep[cote].indexOf(t.id) >= 0 && (r[cote] === null || r[cote] === undefined))
            err.push('rapport.tests[' + i + '] : test « ' + t.id + ' » sans « ' + cote + ' »');
        });
      });
      var m = r.montre;
      if (!err.length && typeOk(m, 'object') && m.piece) {
        var ciq = pieces[m.piece];
        if (ciq && m.ciq && m.ciq !== ciq) err.push('rapport.montre.ciq : « ' + m.ciq + ' » ne correspond pas à la pièce ' + m.piece + ' (' + ciq + ')');
        else if (ciq && !m.ciq) m.ciq = ciq;
      }
    }
    return { rapport: err.length ? null : r, erreurs: err };
  }

  // Même calcul que slug() de tools/essai_rapport.py.
  function slug(s) {
    s = String(s || '').normalize('NFKD').replace(/[̀-ͯ]/g, '').toLowerCase();
    s = s.replace(/[^a-z0-9.]+/g, '-').replace(/^[-.]+|[-.]+$/g, '').slice(0, 40);
    return s.replace(/[-.]+$/, '');
  }
  function cleTapis(t) {
    return (slug((t.fabricant || '') + ' ' + (t.modele || '')) || 'inconnu') + '--' + t.id + '--fw-' + (slug(t.firmware) || 'inconnu');
  }
  function cleMontre(m) {
    return (slug(m.ciq) || slug(m.saisi) || slug(m.piece) || 'inconnu') + '--' + (m.id || 'sans-id') + '--fw-' + (slug(m.firmware) || 'inconnu');
  }
  // Sépare un rapport valide : {tapis: {cle, identite, essai}, montre: {...}} (côtés présents).
  function fiches(r, schema, issue) {
    var rep = schema['x-repartition'], cles = {
      tapis: r.tapis ? cleTapis(r.tapis) : null, montre: r.montre ? cleMontre(r.montre) : null };
    var out = {};
    [['tapis', 'montre'], ['montre', 'tapis']].forEach(function (p) {
      var cote = p[0], autre = p[1];
      if (!r[cote]) return;
      var essai = { date: r.date, etat: r.etat, trotalink: r.trotalink, issue: issue === undefined ? null : issue,
        tests: r.tests.filter(function (t) { return rep[cote].indexOf(t.id) >= 0; }), commentaire: r.commentaire === undefined ? null : r.commentaire };
      essai[autre] = cles[autre];
      out[cote] = { cle: cles[cote], identite: r[cote], essai: essai };
    });
    return out;
  }

  window.TLEssai = { verifier: verifier, slug: slug, cleTapis: cleTapis, cleMontre: cleMontre, fiches: fiches, piecesCiq: piecesCiq };
})();
