'use strict';

const fs = require('fs/promises');
const path = require('path');
const crypto = require('crypto');
const { Transform } = require('stream');
const { pipeline } = require('stream/promises');
const { createWriteStream } = require('fs');

function register(app, { requireAdmin, requirePassword, csrf }) {
  const root = path.join(process.env.DOWNLOADS_CONFIG_PATH ? path.dirname(process.env.DOWNLOADS_CONFIG_PATH) : '/app-data', 'map-themes');
  const guards = [requireAdmin, requirePassword];
  async function read(name, fallback) {
    try { return JSON.parse(await fs.readFile(path.join(root, name), 'utf8')); }
    catch (err) { if (err.code === 'ENOENT') return fallback; throw err; }
  }
  async function write(name, data) {
    const target = path.join(root, name);
    await fs.writeFile(`${target}.tmp`, JSON.stringify(data));
    await fs.rename(`${target}.tmp`, target);
  }
  function check(req) {
    const token = req.get('X-CSRF-Token');
    if (!token || token !== csrf(req)) throw new Error('Sessão expirada. Atualize a página.');
  }
  app.get('/admin/mapas', ...guards, (req, res) => res.render('admin_map_themes', { mapCsrf: csrf(req) }));
  app.get('/admin/mapas/status', ...guards, async (req, res, next) => {
    try { res.json({ catalog: await read('catalog.json', { themes: [], active: 'original' }), job: await read('job.json', null) }); }
    catch (err) { next(err); }
  });
  app.post('/admin/mapas/action', ...guards, async (req, res) => {
    let locked = false;
    let upload;
    try {
      check(req);
      await fs.mkdir(root, { recursive: true });
      await fs.mkdir(path.join(root, 'request.lock'));
      locked = true;
      const previous = await read('job.json', null);
      if (previous && ['queued', 'running'].includes(previous.state)) throw new Error('Aguarde a operação atual terminar.');
      const action = String(req.query.action || '');
      const id = String(req.query.id || '');
      const region = String(req.query.region || '0');
      const catalog = await read('catalog.json', { regions: [] });
      if (!catalog.regions?.some(item => item.id === region)) throw new Error('Selecione uma região válida.');
      if (!/^[a-z][a-z0-9-]{0,39}$/.test(id)) throw new Error('Use um identificador curto, com letras minúsculas, números e hífen.');
      if (!['activate', 'upload'].includes(action)) throw new Error('Operação inválida.');
      const job = { id: crypto.randomUUID(), action, region, theme: id, state: 'queued', created: new Date().toISOString() };
      if (action === 'upload') {
        if (id === 'original') throw new Error('O tema original é reservado.');
        job.label = String(req.query.label || id).trim().slice(0, 80);
        upload = path.join(root, `${job.id}.zip`);
        let size = 0;
        const limit = new Transform({ transform(chunk, encoding, done) {
          size += chunk.length;
          done(size > 512 * 1024 * 1024 ? new Error('O ZIP deve ter até 512 MB.') : null, chunk);
        } });
        await pipeline(req, limit, createWriteStream(upload, { flags: 'wx' }));
        job.archive = path.basename(upload);
      }
      await write('job.json', job);
      res.json({ ok: true, job });
    } catch (err) {
      if (upload) await fs.unlink(upload).catch(() => {});
      res.status(400).json({ error: err.code === 'EEXIST' ? 'Outra operação está sendo enviada.' : err.message });
    } finally {
      if (locked) await fs.rmdir(path.join(root, 'request.lock')).catch(() => {});
    }
  });
}

module.exports = { register };
