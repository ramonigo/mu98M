# MU98M 0.98M - ready packages

Includes Strength+Energy Dark Raven scaling, Fenrir, custom items/maps, shop and /play. Linux AMD64 server, Windows x64 client and JSPI/Asyncify web. No ARM64. Based on [EmanuelCatania/Mu-Linux](https://github.com/EmanuelCatania/Mu-Linux), MIT.

## Downloads

- `mu98m-server-linux-amd64.tar.gz`: binaries, Data and schema/procedures; no production accounts/database.
- `mu98m-client-windows-x64.zip`: main, launcher and models, compiled for `127.0.0.1`. Another host requires rebuilding `client/src/app/config/ServerConfig.h`; Config.ini cannot change compiled host/identity.
- `mu98m-web.tar.gz`: website/admin, editor API, compiled web client and models. Install npm dependencies; no C++ compiler required.
- `SHA256SUMS.txt`: download checksums.

Default MuLinux identity, wire0.97.40, product0.98M. Public launcher starts main but has no update URL: configure your endpoints and signing key for signed updates. No private keys are shipped. Audio is omitted and Windows sound/music start disabled; import authorized audio yourself if desired.

## Native server - Ubuntu22.04 AMD64

Install MySQL8, Python3, libmysqlclient21, libstdc++6, libssl3, libzstd1 and libarchive-tools through apt. Verify with `sha256sum -c SHA256SUMS.txt`.

```sh
tar -xzf mu98m-server-linux-amd64.tar.gz
cd mu98m-server
sudo mysql < sql/CreateDatabase.sql
sudo mysql < sql/Procedures.sql
```

On a NEW database, create your MySQL user and grant access to MuOnline97. This example uses mu_admin at127.0.0.1; choose your own password.

```sh
python3 configure-native.py --host 127.0.0.1 --db-user mu_admin
./mu-data validate Data
./run-server.sh
```

Enter the same DB password. Existing configuration is not overwritten. Four services start in their own directories and log to runtime.log. Ctrl+C stops the session. Ports44405/55901; JoinServer55990 and DataServer55980 are internal. The script sets MU_DATA_PATH and a gateway secret stored in `.runtime.env`. Sample starts one room.

For boot startup use `systemd/mu98m@.service`: adjust /opt/mu98m, create OS user mu98m, install the template and enable four services. Add MU_WEB_GATEWAY_KEY from .runtime.env to systemd services for web support; run-server.sh already loads it.

## Website and web game

Install Node24 (or compatible Node supporting --env-file) and npm. Extract next to mu98m-server:

```sh
tar -xzf mu98m-web.tar.gz
cd mu98m-web
(cd web && npm ci --omit=dev --omit=optional)
(cd editor && npm ci --omit=dev)
python3 configure-web.py --server-dir ../mu98m-server
./run-web.sh
```

Visit http://localhost:8080, /admin and /play. Read generated .env locally for ADMIN_PASS; no fixed administrator password is shipped. Register game accounts through the website. Remote access requires HTTPS, WebSocket and COOP/COEP; the app emits isolation headers. See BUILD.en.md in Git for domains/proxy. Web requires running server/MySQL and cannot be opened as a local HTML file.

## Verification and upgrades

Builds, archive contents and hashes are verified. Public packages omit real database, keys, player history, receipts and operator pet progress. Preserve configuration, Keys, Custom/RavenPets and SQL when upgrading. Do not import fresh schema over an existing database. Full BUILD and DARK-RAVEN guides are in Git.

MySQL: esta compilacao aceita senha de banco de ate31 bytes UTF-8. / This build accepts database passwords up to31 UTF-8 bytes; generated DB passwords use28 ASCII characters.
