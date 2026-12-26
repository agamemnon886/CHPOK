# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions
# are met:
#
# 1. Redistributions of source code must retain the above copyright
#    notice, this list of conditions and the following disclaimer.
#
# 2. Redistributions in binary form must reproduce the above copyright
#    notice, this list of conditions and the following disclaimer in the
#    documentation and/or other materials provided with the distribution.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
# "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
# LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
# A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
# HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
# SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
# LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
# DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
# THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
# (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#
# The documentation (README.md: "Function documentation", "System
# requirements", "Requirements traceability"), in build/docs. The top-level
# Makefile includes this file. make docs-<name> builds build/docs/<name>.pdf in
# the build image (with NATIVE=1, on the host), with its logs in
# build/docs/<name>:
# - for a component of DOCS, Doxygen (1.18 or later) reads
#   misc/docs/Doxyfile.<name>, shows its progress and fails on any warning
#   (warnings.log), and the Makefile of the LaTeX output that it writes
#   makes the PDF;
# - for a book of SRQS (docs/SRQs/<name>.xml), xmllint checks it against
#   the DocBook 5 schema SRQS_RNG and resolves its XIncludes,
#   misc/scripts/trace.py lists the HLRs and their documents for its links,
#   and dblatex (settings in misc/docs/srqs.xsl) makes the PDF.
# Each prints the number of its overfull lines. make docs-trace checks the
# traceability with misc/scripts/trace.py, on the host (with TRACE_STRICT=0,
# functions without requirements and SRQs without HLRs aren't errors).
# make docs builds every document, then checks the traceability. Each
# component of DOC_COMPONENTS has two documents, made from the same
# headers: its Software Requirements Document, <component>_SRD (the
# description, the parameters and the high level requirements of the
# functions), and its Software Design Document, <component>_SDD
# (everything but the high level requirements); make docs-<component>
# builds both.
#
# Modified by Kirill Brazhnikov, 2026-12-26: trace.py is in misc/scripts.

DOC_COMPONENTS := boards kernel shared libpok syspart hypervisor
DOCS := $(foreach c,$(DOC_COMPONENTS),$(c)_SRD $(c)_SDD)
SRQS := JetOS_SRQs Hypervisor_SRQs Libc_SRQs Libm_SRQs
DOCS_TARGETS := $(addprefix docs-,$(DOCS))
COMPONENT_TARGETS := $(addprefix docs-,$(DOC_COMPONENTS))
SRQS_TARGETS := $(addprefix docs-,$(SRQS))
DOCS_OUT := build/docs
SRQS_RNG ?= /usr/share/xml/docbook/schema/rng/5.0/docbook.rng
TRACE_STRICT ?= 1

.PHONY: docs docs-srqs docs-trace clean-docs $(DOCS_TARGETS) \
	$(SRQS_TARGETS) $(COMPONENT_TARGETS)

docs: $(SRQS_TARGETS) $(DOCS_TARGETS)
	@$(MAKE) docs-trace

docs-srqs: $(SRQS_TARGETS)

$(COMPONENT_TARGETS): docs-%: docs-%_SRD docs-%_SDD

$(DOCS_TARGETS): docs-%: $(PREPARE)
	@$(INSIDE) 'o=$(DOCS_OUT)/$*; rm -rf $$o; mkdir -p $$o; \
	echo "==== $$o.pdf"; \
	JETOS_FEATURES="$(JETOS_FEATURES)" \
		LIBPOK_FEATURES="$(LIBPOK_FEATURES)" \
		doxygen misc/docs/Doxyfile.$*; \
	make -C $$o/latex > $$o/latex.log 2>&1 || \
		{ tail -20 $$o/latex.log; exit 1; }; \
	cp $$o/latex/refman.pdf $$o.pdf; \
	echo "  $$(grep -c ^Overfull $$o/latex/refman.log) overfull lines"'

$(SRQS_TARGETS): docs-%: $(PREPARE)
	@$(INSIDE) 'o=$(DOCS_OUT)/$*; rm -rf $$o; mkdir -p $$o; \
	echo "==== $$o.pdf"; \
	xmllint --xinclude --noout --relaxng $(SRQS_RNG) docs/SRQs/$*.xml; \
	xmllint --xinclude --output $$o/$*.xml docs/SRQs/$*.xml; \
	python3 misc/scripts/trace.py --hlrdocs $$o/hlrdocs.xml; \
	dblatex -d --tmpdir=$$o/tex -p misc/docs/srqs.xsl \
		-P jetos.hlrdocs=$$PWD/$$o/hlrdocs.xml -o $$o.pdf \
		$$o/$*.xml > $$o/dblatex.log 2>&1 || \
		{ tail -20 $$o/dblatex.log; exit 1; }; \
	echo "  $$(grep -c ^Overfull $$o/tex/$*.log) overfull lines"'

docs-trace:
	@python3 misc/scripts/trace.py --check \
		$(if $(filter 0,$(TRACE_STRICT)),--no-strict)

clean-docs:
	rm -rf $(DOCS_OUT)
