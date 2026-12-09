# LM-daw Offloading Setup
# Server: 192.168.1.105 (this machine)
# Client: 192.168.1.138

## Overview
This setup allows the server to offload builds to the client machine while keeping
the project directory `/media/klingeris12/SSD/Projects/LM-daw/` synced between both sides.

## Prerequisites
1. Both machines must be on the same network (192.168.1.x)
2. SSH server must be running on the client (192.168.1.138)
3. SSH client is already available on the server

## Step 1: Set up SSH on the Client (192.168.1.138)
Run these commands on the CLIENT machine:

```bash
# Install SSH server
sudo apt-get update
sudo apt-get install -y openssh-server

# Enable and start SSH service
sudo systemctl enable ssh
sudo systemctl start ssh

# Create the user's SSH directory if not exists
mkdir -p /home/klingeris12/.ssh
chmod 700 /home/klingeris12/.ssh

# Add the server's public key to authorized_keys
# The server public key is: ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAACAQCzna/KUm/VxWmL7whlny3nzJCCbWvOGfFq5o3fZ+Wjw9eLl00Zq53vrpBwEnluvNp/RF87aRJB+hd10yEjcKk/DAiauT/19aWCzIYvUUsH1S66LadyOC3XTOyuGOD9Gt/rQN/LBmE/z+gjnVGZOJSH3dqbdGK8lpUzH7vdD2EnHxQW+nMi7YUG0iWflD9FIrKw8zYkoo2eIKmrlJtv82jQbALUVadBiY4tk/lsNIjAjM9inmqu7Kaa5OHvtJpcdy9pjBt8pyplN/uSF/VP0sm0RMSQDCEvUPr13jpNywNGOtpitJY01TYur67OQsEgFyirYFoYebu1V7ivjDQiNTI/HvWczGnbdRgfIiQQC2ckIf+xceOwzDnBEn/I/CZmJNoZ/Pu7EQhJR6dv77stjn9WL3s6SX/i9AEtRoqk4e5ACZk1+sAqKKHRCMWFL9NPol5HyEJb2ugDrUVvKRC7GhLIN/9QN/HxwRV2C9yvsGICmzt1KOGUs1Jj+TIJYz4bl09ZcoWEhSbGFhlxRzlxFj33IPUqPjJH3sCBVFb6ca18MgKwFjVxq0BPOYo07Tvh1AC6h8MRxTSLoBNvhS7G8zEuYSLtSS3ZgGC/MAyIgLNWTB+2Quwr0205jK6LSLV+8liOGQZsa5VmyvcoKPEKY7Hz5hKwVADbl1epb1bHk0p/GQ== klingeris12@host

echo "ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAACAQCzna/KUm/VxWmL7whlny3nzJCCbWvOGfFq5o3fZ+Wjw9eLl00Zq53vrpBwEnluvNp/RF87aRJB+hd10yEjcKk/DAiauT/19aWCzIYvUUsH1S66LadyOC3XTOyuGOD9Gt/rQN/LBmE/z+gjnVGZOJSH3dqbdGK8lpUzH7vdD2EnHxQW+nMi7YUG0iWflD9FIrKw8zYkoo2eIKmrlJtv82jQbALUVadBiY4tk/lsNIjAjM9inmqu7Kaa5OHvtJpcdy9pjBt8pyplN/uSF/VP0sm0RMSQDCEvUPr13jpNywNGOtpitJY01TYur67OQsEgFyirYFoYebu1V7ivjDQiNTI/HvWczGnbdRgfIiQQC2ckIf+xceOwzDnBEn/I/CZmJNoZ/Pu7EQhJR6dv77stjn9WL3s6SX/i9AEtRoqk4e5ACZk1+sAqKKHRCMWFL9NPol5HyEJb2ugDrUVvKRC7GhLIN/9QN/HxwRV2C9yvsGICmzt1KOGUs1Jj+TIJYz4bl09ZcoWEhSbGFhlxRzlxFj33IPUqPjJH3sCBVFb6ca18MgKwFjVxq0BPOYo07Tvh1AC6h8MRxTSLoBNvhS7G8zEuYSLtSS3ZgGC/MAyIgLNWTB+2Quwr0205jK6LSLV+8liOGQZsa5VmyvcoKPEKY7Hz5hKwVADbl1epb1bHk0p/GQ== klingeris12@host" >> /home/klingeris12/.ssh/authorized_keys

# Set proper permissions
chmod 600 /home/klingeris12/.ssh/authorized_keys
chown klingeris12:klingeris12 /home/klingeris12/.ssh -R

# Restart SSH to pick up changes
sudo systemctl restart ssh

echo "SSH server setup complete on client!"
echo "You can now test: ssh klingeris12@192.168.1.105"
```

## Step 2: Verify SSH Connection
Test that SSH works from server to client:

```bash
ssh klingeris12@192.168.1.138
# Should log in without password prompt
# Type "exit" to disconnect
```

## Step 3: Setup Scripts on Server
The following scripts have been placed in `/media/klingeris12/SSD/Projects/LM-daw/`:

### offload-sync.sh - Sync directory between server and client
```bash
# Sync server -> client (default)
./offload-sync.sh

# Sync client -> server
./offload-sync.sh client->server

# Sync both directions
./offload-sync.sh both
```

### offload-build.sh - Trigger build on client
```bash
# Run build on client (syncs first, then builds)
./offload-build.sh

# Run with build options
./offload-build.sh CLEAN=1 BUILD_TYPE=Release
```

### offload-setup.sh - Initial setup script (run on server)
```bash
bash offload-setup.sh
# Sets up cron sync, SSH key deployment, and creates the other scripts
```

## Step 4: Cron Job for Continuous Sync
A cron job has been set up to sync the directory every 5 minutes:
- Runs: `*/5 * * * * rsync -avz --delete /media/klingeris12/SSD/Projects/LM-daw/ klingeris12@192.168.1.138:/media/klingeris12/SSD/Projects/LM-daw/`
- This ensures both sides always have the same files

## Usage

### 1. Keep directories synced
The cron job handles automatic syncing every 5 minutes.
Or manually:
```bash
./offload-sync.sh          # server -> client
./offload-sync.sh both     # both directions
```

### 2. Trigger build on client
```bash
./offload-build.sh
```

This will:
1. Sync the latest source files to the client
2. Run `./build-lm-daw.sh` on the client machine
3. Stream the build output to the terminal
4. Save a log at `/media/klingeris12/SSD/Projects/LM-daw/build-client.log`

### 3. Full offloading workflow
```bash
# Make sure everything is synced
./offload-sync.sh

# Trigger the build on the client
./offload-build.sh CLEAN=1 BUILD_TYPE=Release JOBS=4
```

## Troubleshooting

### SSH Connection Refused
If `ssh klingeris12@192.168.1.138` fails with "Connection refused":
1. Ensure SSH server is installed on the client: `sudo apt-get install openssh-server`
2. Ensure SSH is running: `sudo systemctl start ssh`
3. Verify the firewall allows port 22
4. Check that the public key is in `~/.ssh/authorized_keys` on the client

### Build Fails on Client
- The build script will stream output and save a log file
- Check `build-client.log` for errors
- Ensure ccache and build dependencies are installed on the client

### Sync Issues
- Verify rsync is available on both machines
- Check that the directory path `/media/klingeris12/SSD/Projects/LM-daw/` exists identically on both
- Review the cron job: `crontab -l`
```
