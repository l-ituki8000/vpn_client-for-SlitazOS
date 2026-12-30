# vpn_client-for-SlitazOS
An ultra-lightweight VPN client for SliTaz, implemented in C, with support strictly limited to OpenVPN and WireGuard.

⚠ All code made by Gemini4 Hydrogen. Creator only provided info. / 全部代码由 Gemini4 Hydrogen编写，制作者仅提供信息。 / 全コードGemini4 Hydrogen制作。制作者は情報提供のみ。

# SliTaz OpenVPN GUI

An ultra-lightweight VPN client GUI written in C (GTK+ 2.0) specifically designed for SliTaz Linux.  
专为 SliTaz Linux 设计的超轻量级 C 语言 (GTK+ 2.0) OpenVPN 图形界面客户端。  
SliTaz Linux 向けに設計された、C言語（GTK+ 2.0）製の超軽量 OpenVPN クライアント GUI です。

---

## English

### Features
* **Ultra-lightweight**: Native C binary using GTK+ 2.0 with minimal resource usage.
* **Auto-Detection**: Automatically loads `.ovpn` files from `/home/usr/Documents/OpenVPN`.
* **Conflict Management**: Detects running external VPNs (OpenVPN, WireGuard, SoftEther, OpenConnect) and offers a force-switch option.
* **Credential Saving**: Saves the last used configuration and credentials locally (`0600` permissions).

### Requirements & Build
Requires `gtk+-2.0` development headers and `openvpn` installed.

```bash
gcc vpn_gui.c -o vpn_gui `pkg-config --cflags --libs gtk+-2.0`
```

### Usage
Place your `.ovpn` files in `/home/usr/Documents/OpenVPN` and run with root privileges (required for `tun` device and `openvpn` execution):

```bash
sudo ./vpn_gui
```

---

## 简体中文

### 主要功能
* **超轻量级**：基于 C 语言和 GTK+ 2.0 开发，内存与 CPU 占用极低。
* **自动读取配置**：自动扫描 `/home/usr/Documents/OpenVPN` 目录下的 `.ovpn` 配置文件。
* **冲突检测与强制切换**：自动检测后台运行的其他 VPN 客户端（OpenVPN、WireGuard、SoftEther、OpenConnect），并提供一键强制切换功能。
* **账号密码保存**：本地保存上次使用的配置及认证信息（文件权限自动设为 `0600`）。

### 编译依赖与方法
需要安装 `gtk+-2.0` 开发包以及 `openvpn`。

```bash
gcc vpn_gui.c -o vpn_gui `pkg-config --cflags --libs gtk+-2.0`
```

### 使用方法
将 `.ovpn` 配置文件放入 `/home/usr/Documents/OpenVPN` 目录，然后使用 root 权限运行（创建 `tun` 网卡和启动 OpenVPN 需要管理员权限）：

```bash
sudo ./vpn_gui
```

---

## 日本語

### 特徴
* **超軽量動作**：C言語と GTK+ 2.0 で書かれたネイティブバイナリで、省リソースで軽快に動作します。
* **自動ファイル読み込み**：`/home/usr/Documents/OpenVPN` 内の `.ovpn` ファイルを自動でリストアップします。
* **競合検知＆強制切替**：外部で起動中の VPN（OpenVPN, WireGuard, SoftEther, OpenConnect）を検知し、ボタン一つで強制的に切り替える機能を備えています。
* **設定・認証情報の保存**：前回使用した設定ファイルとID/パスワードをローカルに保存します（パーミッション `0600` で保護）。

### ビルド方法
`gtk+-2.0` の開発パッケージと `openvpn` が必要です。

```bash
gcc vpn_gui.c -o vpn_gui `pkg-config --cflags --libs gtk+-2.0`
```

### 使い方
`/home/usr/Documents/OpenVPN` に `.ovpn` ファイルを配置し、管理者権限（`tun` デバイス操作や OpenVPN 起動に必要）で実行してください。

```bash
sudo ./vpn_gui
```

---

## License
MIT License
