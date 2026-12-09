#!/bin/bash
# Minimal SSH setup for LM-daw offloading
# Copy this file to client (192.168.1.138) and run: bash setup-client-ssh.sh

apt-get install -y openssh-server >/dev/null 2>&1
systemctl enable ssh 2>/dev/null
systemctl start ssh 2>/dev/null

mkdir -p /home/klingeris12/.ssh
chmod 700 /home/klingeris12/.ssh

# Server public key
cat > /home/klingeris12/.ssh/authorized_keys << 'KEYEOF'
ssh-rsa AAAAB3NzaC1yc2EAAAADAQABAAACAQCzna/KUm/VxWmL7whlny3nzJCCbWvOGfFq5o3fZ+Wjw9eLl00Zq53vrpBwEnluvNp/RF87aRJB+hd10yEjcKk/DAiauT/19aWCzIYvUUsH1S66LadyOC3XTOyuGOD9Gt/rQN/LBmE/z+gjnVGZOJSH3dqbdGK8lpUzH7vdD2EnHxQW+nMi7YUG0iWflD9FIrKw8zYkoo2eIKmrlJtv82jQbALUVadBiY4tk/lsNIjAjM9inmqu7Kaa5OHvtJpcdy9pjBt8pyplN/uSF/VP0sm0RMSQDCEvUPr13jpNywNGOtpitJY01TYur67OQsEgFyirYFoYebu1V7ivjDQiNTI/HvWczGnbdRgfIiQQC2ckIf+xceOwzDnBEn/I/CZmJNoZ/Pu7EQhJR6dv77stjn9WL3s6SX/i9AEtRoqk4e5ACZk1+sAqKKHRCMWFL9NPol5HyEJb2ugDrUVvKRC7GhLIN/9QN/HxwRV2C9yvsGICmzt1KOGUs1Jj+TIJYz4bl09ZcoWEhSbGFhlxRzlxFj33IPUqPjJH3sCBVFb6ca18MgKwFjVxq0BPOYo07Tvh1AC6h8MRxTSLoBNvhS7G8zEuYSLtSS3ZgGC/MAyIgLNWTB+2Quwr0205jK6LSLV+8liOGQZsa5VmyvcoKPEKY7Hz5hKwVADbl1epb1bHk0p/GQ== klingeris12@host
KEYEOF

chmod 600 /home/klingeris12/.ssh/authorized_keys
chown klingeris12:klingeris12 /home/klingeris12/.ssh -R
systemctl restart ssh 2>/dev/null || service ssh restart 2>/dev/null

echo "=== SSH Ready ==="
echo "Try: ssh klingeris12@192.168.1.105"