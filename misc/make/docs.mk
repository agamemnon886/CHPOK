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
# the build image, with its logs in build/docs/<name>:
# - for a document of DOCS, Doxygen (1.18 or later) reads its Doxyfile
#   (Doxyfile.<name> in a directory docs), shows its progress and fails on
#   any warning (warnings.log), and the Makefile of the LaTeX output that it
#   writes makes the PDF;
# - for a book of SRQS (<name>.xml in a directory docs: those of the system
#   requirements, and the FACE conformance), xmllint checks it
#   against the DocBook 5 schema SRQS_RNG and resolves its XIncludes,
#   misc/scripts/check_source/trace.py lists the HLRs and their documents for
#   its links, and dblatex (settings in misc/configs/docs/srqs.xsl) makes the
#   PDF.
# The packages and the libraries have such a directory docs each: a new one
# only has to bring its own.
# Each prints the number of its overfull lines. make docs-trace checks the
# traceability with the same script (with TRACE_STRICT=0, functions without
# requirements and SRQs without HLRs aren't errors).
# make docs builds every document, then checks the traceability. Each
# component of DOC_COMPONENTS has two documents, made from the same
# headers: its Software Requirements Document, <component>_SRD (the
# description, the parameters and the high level requirements of the
# functions), and its Software Design Document, <component>_SDD
# (everything but the high level requirements); make docs-<component>
# builds both.
#
# Modified by Kirill Brazhnikov, 2026-12-26: trace.py is in
# misc/scripts/check_source; it finds the Doxyfiles and the books in the
# directories docs of the packages and libraries.
#
# Modified by Kirill Brazhnikov, 2026-12-27: make docs-trace runs in the build
# image too, not with the Python of the host. LIBPOK_FEATURES is renamed
# LIBS_FEATURES.
#
# Modified by Kirill Brazhnikov, 2026-12-31: the book FACE_Conformance.

DOCS_DIRS := $(wildcard jetos/*/docs jetos/*/*/docs hypervisor/docs \
	hypervisor/*/*/docs)
DOXYFILES := $(wildcard $(DOCS_DIRS:%=%/Doxyfile.*))
BOOKS := $(wildcard $(DOCS_DIRS:%=%/*_SRQs.xml) \
	$(DOCS_DIRS:%=%/*_Conformance.xml))
DOCS := $(sort $(patsubst Doxyfile.%,%,$(notdir $(DOXYFILES))))
DOC_COMPONENTS := $(patsubst %_SRD,%,$(filter %_SRD,$(DOCS)))
SRQS := $(basename $(notdir $(BOOKS)))
DOCS_TARGETS := $(addprefix docs-,$(DOCS))
COMPONENT_TARGETS := $(addprefix docs-,$(DOC_COMPONENTS))
SRQS_TARGETS := $(addprefix docs-,$(SRQS))
DOCS_OUT := build/docs
SRQS_RNG := /usr/share/xml/docbook/schema/rng/5.0/docbook.rng
TRACE_STRICT ?= 1
# The address of the FACE Technical Standard, 3.2, for the links from the
# numbers of the rows in FACE_Conformance.pdf. A browser opens a PDF at the page
# that a link names, but The Open Group gives its PDF only after a login: this
# is the web page about it. A copy opens at the page:
# make docs-FACE_Conformance FACE_STANDARD=file:///<directory>/<file>.pdf
FACE_STANDARD ?= https://publications.opengroup.org/c232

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
		LIBS_FEATURES="$(LIBS_FEATURES)" \
		doxygen $(filter %/Doxyfile.$*,$(DOXYFILES)); \
	make -C $$o/latex > $$o/latex.log 2>&1 || \
		{ tail -20 $$o/latex.log; exit 1; }; \
	cp $$o/latex/refman.pdf $$o.pdf; \
	echo "  $$(grep -c ^Overfull $$o/latex/refman.log) overfull lines"'

$(SRQS_TARGETS): docs-%: $(PREPARE)
	@$(INSIDE) 'o=$(DOCS_OUT)/$*; rm -rf $$o; mkdir -p $$o; \
	b=$(filter %/$*.xml,$(BOOKS)); echo "==== $$o.pdf"; \
	xmllint --xinclude --noout --relaxng $(SRQS_RNG) $$b; \
	xmllint --xinclude --output $$o/$*.xml $$b; \
	python3 misc/scripts/check_source/trace.py \
		--hlrdocs $$o/hlrdocs.xml $$b; \
	dblatex -d --tmpdir=$$o/tex -p misc/configs/docs/srqs.xsl \
		-P jetos.hlrdocs=$$PWD/$$o/hlrdocs.xml \
		-P jetos.facestandard="$(FACE_STANDARD)" -o $$o.pdf \
		$$o/$*.xml > $$o/dblatex.log 2>&1 || \
		{ tail -20 $$o/dblatex.log; exit 1; }; \
	echo "  $$(grep -c ^Overfull $$o/tex/$*.log) overfull lines"'

docs-trace: $(PREPARE)
	@$(INSIDE) 'python3 misc/scripts/check_source/trace.py --check \
		$(if $(filter 0,$(TRACE_STRICT)),--no-strict)'

clean-docs:
	rm -rf $(DOCS_OUT)
