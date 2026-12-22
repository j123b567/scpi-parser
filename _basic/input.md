---
title: Input processing
order: 22
---

Pass all received data to [`SCPI_Input()`]({{ site.baseurl }}/api/SCPI_Input) as they arrive. Data can be split at any position.

* Each command is executed as soon as its terminator (`;` or LF) arrives, before the rest of the message is received.
* LF ends the message. CR LF is also accepted, because CR is white space. A lone CR does not end the message.
* `SCPI_Input(context, NULL, 0)` signals the end of the message without LF, e.g. END of GPIB, USBTMC or VXI-11, or a timeout.
* Call [`SCPI_InputClear()`]({{ site.baseurl }}/api/SCPI_InputClear) to discard an incomplete command when a client disconnects.

If you already have the complete message in your own writable buffer, you can use [`SCPI_Parse()`]({{ site.baseurl }}/api/SCPI_Parse) instead.

Input buffer
---

The buffer must hold the header path and one command with its parameters, plus one byte. It does not need to hold the whole message. The longest parameter, e.g. an arbitrary block, usually determines the size.

Longer input gives -363 "Input buffer overrun" and the rest of the message is discarded. Commands before it stay executed.

More commands in one message
---

A command after `;` is relative to the path of the previous one: `CONF:VOLT:DC 1;AC 2` is the same as `CONF:VOLT:DC 1;:CONF:VOLT:AC 2`. Common commands like `*CLS` do not change the path. A new message starts from the root.

Responses of more queries in one message are separated by `;` and the whole response ends with LF, e.g. `*IDN?;*OPC?` returns `MANUFACTURER,MODEL,0,1.0;1`.

An invalid command is not executed and its error is reported. Other commands of the message are executed.

Accepted syntax
---

The complete grammar is in [`doc/scpi.abnf`](https://github.com/j123b567/scpi-parser/blob/master/doc/scpi.abnf). Not supported are

* arbitrary blocks of indefinite length (`#0`)
* nested expressions
* module channel lists and channel names in channel lists
