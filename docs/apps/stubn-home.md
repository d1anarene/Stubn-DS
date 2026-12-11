# Stubn Home — the DS as a remote for your home

Switch lights, run scenes and read sensors from the couch with a DS. Stubn
Home talks to **Home Assistant** (all its devices) and directly to
**Shelly** Gen2+ relays, over the home Wi-Fi.

Status: first DS version. The ROM (`home.nds`) connects with dswifi, shows
the devices of `home.cfg` as tiles and switches them; screens in German,
Italian, English and South Tyrolean. Everything is tested against a
simulated home, but it has **not yet run on a real console** against a real
Home Assistant (HW-20 in `HARDWARE_TESTS.md`).

## What the DS can and cannot do

Checked against the BlocksDS headers (dswifi 0.4.2):

| | DS / DS Lite | DSi (DSi mode) |
| --- | --- | --- |
| Open Wi-Fi, WEP | yes | yes |
| WPA2 (AES, personal) | **no** (hardware) | yes (`WIFI_ATTEMPT_DSI_MODE`) |
| TCP/IP (lwIP sockets, non-blocking, `poll`) | yes | yes |
| DNS (`getaddrinfo`) | yes | yes |
| mDNS names such as `homeassistant.local` | no | no |
| TLS / `https://` | no | no |

Consequences:

- **Use IP addresses** in the config (`http://192.168.1.10:8123`). Give Home
  Assistant and the Shellys fixed addresses in your router.
- **Plain HTTP on your home network.** Anyone on the same network could read
  the traffic, including the token. Use a network you trust. Never forward
  Home Assistant's HTTP port to the internet for this.
- **An original DS needs an open or WEP network.** Don't weaken your main
  Wi-Fi for that. Use a separate guest/IoT network or a travel router that
  only reaches Home Assistant. On a DSi (or 3DS in DSi mode) the normal WPA2
  network works.

## Setup

1. In Home Assistant, open your profile, then *Security*, then *Long-lived
   access tokens*, and create a token. Better: create a separate user
   "Stubn DS" first and make the token as that user.
2. Write `home.cfg` on your computer and copy it to the SD card as
   `/data/stubn-home/home.cfg`:

```ini
# Stubn Home
[wifi]
# Optional: without it, the console's own Wi-Fi settings are used.
ssid = Stube
password = my-wifi-password

[homeassistant]
url = http://192.168.1.10:8123
token = eyJhbGciOi...the whole long token...

[device]
name = Stubenlicht
room = Stube
entity = light.stube

[device]
# No name: Home Assistant's friendly name is shown.
entity = sensor.temperatur_stube

[device]
name = Gartenfest
entity = scene.gartenfest

[device]
name = Kaffeemaschine
shelly = 192.168.1.40
switch = 0
# Only if the Shelly has a password (the user is always "admin").
password = coffee
```

Rules:
- Lines starting with `#` or `;` are comments.
- Values are everything after `=`, so a `#` inside a password is kept.
- Up to 30 devices.
- A device with both `entity` and `shelly` uses the one that comes last.

What each entity does:

| Entity | On the DS |
| --- | --- |
| `light.*` | on/off; brightness with −/+ |
| `switch.*`, `input_boolean.*`, `fan.*`, `automation.*` | on/off |
| `scene.*`, `script.*` | run |
| `button.*` | press |
| everything else (`sensor.*`, `binary_sensor.*`, `climate.*`, …) | shows the state and unit |

Mistakes in the file appear on the DS with their line number:
- unknown section or key
- `https://` used
- a bad address or number
- a device without `entity` or `shelly`
- a Home Assistant device without `[homeassistant]` url and token

## Using it

Start `home.nds`. The app connects to Wi-Fi and opens the device tiles as
soon as the connection is up. If something is wrong it stays on the
**connection screen**, which says what to do. Typical messages:
- no `home.cfg` on the card
- the network is not in range
- WPA2 on a DS
- a wrong password
- mistakes in `home.cfg`, with their line numbers

| | Buttons | Touch |
| --- | --- | --- |
| Choose a device | D-pad (two columns) | tap its tile |
| Switch / run | A | tap the tile |
| Brighter / darker (lights) | X / Y (10 % steps) | + / − on the tile |
| Pages (6 tiles each) | L / R | < / > |
| Menu | START | *Menü* |
| Connection screen | SELECT | *Menü* → *Verbindung* |

The top screen shows the chosen device large: its name, room, state,
brightness and any error (e.g. "Abgelehnt: Token oder Passwort prüfen").

The menu has *Alle aktualisieren* (ask every device again), *Verbindung*
and the language. The language is saved in
`/data/stubn-home/settings.dat`.

## How it talks to the devices

**Home Assistant** REST API (checked against the official developer docs):

- `GET /api/states/<entity_id>` returns `state` and
  `attributes.friendly_name`, `unit_of_measurement` and `brightness` (0–255).
- `POST /api/services/<domain>/turn_on|turn_off` with
  `{"entity_id": "…"}`. Lights also take `"brightness_pct": N`. Scenes and
  scripts use `turn_on`; buttons use `button/press`.
- Header `Authorization: Bearer <token>`.
- Answers 401 (wrong token) and 404 (unknown entity) appear at the device.

**Shelly Gen2+** RPC over HTTP GET (checked against the Shelly API docs):

- `/rpc/Switch.GetStatus?id=N` returns `output` (on/off) and `apower` (watts).
- `/rpc/Switch.Set?id=N&on=true|false`.
- **Password-protected Shellys** answer 401 with a `WWW-Authenticate: Digest`
  challenge (SHA-256, RFC 7616, user `admin`). Stubn Home answers it and
  keeps the challenge for the next requests. The SHA-256 and the digest are
  tested against the FIPS and RFC 7616 example values.
- Gen1 Shellys (`/relay/0?turn=on`) are not supported yet.

**Polling and timing**
- One request at a time, each on its own connection (`Connection: close`).
- Commands go before refreshes. A command shows the new state at once, then
  the device is read back to confirm it.
- Every device is refreshed about every 10 seconds, never more than 3
  requests a second.
- A request that gets no answer within 6 seconds marks the device as
  unreachable.

## Code

`apps/home/src/`, namespace `home`, no dependencies beyond the C++ library:

| File | What |
| --- | --- |
| `config.*` | `home.cfg` parser with line-numbered problems |
| `http.*` | request builder; incremental response parser (Content-Length, chunked, until-close), size limits |
| `json.*` | find values by path, unescape strings (incl. `\u` surrogates), no floats |
| `sha256.*` | SHA-256 and HTTP digest (RFC 7616) |
| `network.hpp` | non-blocking Wi-Fi/TCP interface the platform implements |
| `client.*` | one HTTP exchange at a time, advanced per frame, with timeout |
| `house.*` | devices, states, command queue, polling, Shelly login |
| `strings.*` | every text in four languages |
| `app.*` | screens, buttons and touch, drawing |
| `nds/network_nds.*` | dswifi: scan, connect (WPA2 only in DSi mode), non-blocking lwIP sockets |
| `host/fake_network.hpp` | simulated network for tests and previews |
| `host/demo_home.hpp` | a demo home (Home Assistant and a Shelly plug) for previews and app tests |

Tests: `tests/home/` covers the protocols, the config file, and the whole
flow against a simulated Home Assistant and a password-protected Shelly.

## Plan

1. ✅ DS network layer:
   - `Wifi_InitDefault(INIT_ONLY | WIFI_ATTEMPT_DSI_MODE)`
   - `Wifi_ConnectSecureAP` after a scan for the network from `[wifi]`, or `Wifi_AutoConnect` with the console's saved networks
   - non-blocking sockets with `poll`
   - the `arm7_dswifi` core
2. ✅ Screens in four languages, touch and buttons:
   - connection screen with advice
   - device tiles with −/+ and pages
   - the focused device on the top screen
3. Hardware check on a DS (WEP/open) and a DSi (WPA2): HW-20.
4. Rooms as pages, Gen1 Shelly, `climate` (target temperature ±), covers
   (open/stop/close).
