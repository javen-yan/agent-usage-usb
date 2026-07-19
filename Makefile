.PHONY: host host-test host-once firmware firmware-upload clean

HOST_DIR := cmd/agent-usage-usb
PIO_ENV ?= lcd_st7789
UPLOAD_PORT ?=

host:
	cd $(HOST_DIR) && go build -o agent-usage-usb .

host-test:
	cd $(HOST_DIR) && gofmt -w main.go && go test ./...

host-once:
	cd $(HOST_DIR) && ./agent-usage-usb -once

firmware:
	pio run -e $(PIO_ENV)

firmware-upload:
ifndef UPLOAD_PORT
	$(error UPLOAD_PORT is required, for example: make firmware-upload UPLOAD_PORT=/dev/cu.usbserial-120)
endif
	pio run -e $(PIO_ENV) -t upload --upload-port $(UPLOAD_PORT)

clean:
	rm -rf .pio/build dist
	rm -f $(HOST_DIR)/agent-usage-usb $(HOST_DIR)/agent-usage-usb.exe
