# ==================== SSH 远程传输配置 ====================
# 远程主机地址 (IP 或主机名)
REMOTE_HOST = 10.70.90.218
# 远程主机用户名
REMOTE_USER = orangepi
# 远程主机密码 (使用 sshpass 自动输入)
REMOTE_PASS = orangepi
# 远程主机上的目标路径
REMOTE_PATH = ~/app

# SSH 端口 (默认22)
REMOTE_PORT = 22

# 完整的远程地址
REMOTE_DEST = $(REMOTE_USER)@$(REMOTE_HOST):$(REMOTE_PATH)

# SSH/SCP 命令 (带密码)
SSHPASS = sshpass -p '$(REMOTE_PASS)'
SCP_CMD = $(SSHPASS) scp -P $(REMOTE_PORT) -o StrictHostKeyChecking=no
SSH_CMD = $(SSHPASS) ssh -p $(REMOTE_PORT) -o StrictHostKeyChecking=no

.PHONY: run deploy upload

# 部署到远程主机
deploy: $(TARGET)
	@echo "📦 正在上传 $(TARGET) 到 $(REMOTE_DEST)..."
	$(SCP_CMD) $(TARGET) $(REMOTE_DEST)
	@echo "✅ 上传完成!"

# 部署并运行
run: deploy
	@echo "🚀 正在远程执行 $(TARGET)..."
	$(SSH_CMD) $(REMOTE_USER)@$(REMOTE_HOST) "cd $(REMOTE_PATH) && ./$(TARGET)"

# 仅上传 (不编译)
upload:
	@echo "📦 正在上传 $(TARGET) 到 $(REMOTE_DEST)..."
	$(SCP_CMD) $(TARGET) $(REMOTE_DEST)
	@echo "✅ 上传完成!"

# 仅运行
run_only:
	@echo "🚀 正在远程执行 $(TARGET)..."
	$(SSH_CMD) $(REMOTE_USER)@$(REMOTE_HOST) "cd $(REMOTE_PATH) && ./$(TARGET)"