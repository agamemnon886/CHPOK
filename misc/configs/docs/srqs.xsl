<?xml version="1.0" encoding="UTF-8"?>
<!--
  Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>

  Redistribution and use in source and binary forms, with or without
  modification, are permitted provided that the following conditions
  are met:

  1. Redistributions of source code must retain the above copyright
     notice, this list of conditions and the following disclaimer.

  2. Redistributions in binary form must reproduce the above copyright
     notice, this list of conditions and the following disclaimer in the
     documentation and/or other materials provided with the distribution.

  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
  HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

  Modified by Kirill Brazhnikov, 2026-12-26: a comment says that the documents
  are written into build/docs; moved from misc/docs/srqs.xsl.
-->
<!--
  The dblatex settings of the system requirements documents
  (docs/SRQs/*.xml, built by `make docs`): no table of collaborators and
  no revision history after the title page, the sections of the
  requirements in the table of contents, and no hyphenation, so that no
  word or requirement identifier is broken across lines.

  Modified by Kirill Brazhnikov, 2026-11-16: the Traceability of a
  requirement (a list of long identifiers) is ragged right, so that it
  doesn't stick out of the margin, and lists its identifiers one per
  line, bold and dark green, each a link to its place in the function
  documentation; the identifiers of the requirements are dark red. The
  HLRs of a Traceability are plain identifiers (no phrase elements, so
  that long ones fit in a line), and the document of each one comes from
  the list that make writes from the C files (jetos.hlrdocs).

  Modified by Kirill Brazhnikov, 2026-11-19: the list of the HLRs and their
  documents (jetos.hlrdocs) is written by misc/docs/trace.py; the field
  Traceability of a requirement is called Traces To:; the identifiers of the
  HLRs start with HLRQ_.

  Modified by Kirill Brazhnikov, 2026-12-05: the HLRs of each component are
  in its Software Requirements Document, <component>_SRD.pdf.

  Modified by Kirill Brazhnikov, 2026-12-06: the HLRs of libpok's C library
  and mathematical library are in libpok_SRD.pdf; a Traces To: field may be
  empty while the HLRs of its requirement are written.

  Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
  of the libraries.

  Modified by Kirill Brazhnikov, 2026-12-31: the tables of the FACE matrix
  (jetos/kernel/docs/FACE/matrix.xml).
-->
<xsl:stylesheet xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
                version="1.0">
  <xsl:param name="doc.collab.show">0</xsl:param>
  <xsl:param name="latex.output.revhistory">0</xsl:param>
  <xsl:param name="doc.lot.show"></xsl:param>
  <xsl:param name="toc.section.depth">1</xsl:param>
  <xsl:param name="doc.section.depth">2</xsl:param>
  <xsl:param name="latex.hyperparam">colorlinks,linkcolor=black</xsl:param>
  <xsl:param name="latex.begindocument">
    <xsl:text>\hyphenpenalty=10000 \exhyphenpenalty=10000&#10;</xsl:text>
    <xsl:text>\sloppy&#10;</xsl:text>
    <!-- No break inside a file name or a literal either. -->
    <xsl:text>\def\UrlBreaks{}&#10;</xsl:text>
    <xsl:text>\def\UrlBigBreaks{}&#10;</xsl:text>
    <xsl:text>\def\dbz{}&#10;</xsl:text>
    <!-- The colors of the identifiers: SRQ dark red, HLR dark green
         (the same as in Doxyfile.common). -->
    <xsl:text>\usepackage{xcolor}&#10;</xsl:text>
    <xsl:text>\definecolor{jetossrq}{RGB}{139,0,0}&#10;</xsl:text>
    <xsl:text>\definecolor{jetoshlr}{RGB}{0,100,0}&#10;</xsl:text>
    <!-- Brown, for a row of the FACE matrix that is partly met, and blue, for
         a link to a page on the web. -->
    <xsl:text>\definecolor{jetospartly}{RGB}{150,75,0}&#10;</xsl:text>
    <xsl:text>\definecolor{jetoslink}{RGB}{0,0,180}&#10;</xsl:text>
    <!-- Room between the lines of a table and its text. -->
    <xsl:text>\usepackage{array}&#10;</xsl:text>
    <xsl:text>\setlength{\extrarowheight}{3pt}&#10;</xsl:text>
    <xsl:text>\usepackage{needspace}&#10;</xsl:text>
    <!-- \jetosurl{address}{text}: a link that a browser opens. \href is the
         same, but not for an address with file: a browser doesn't follow the
         kind of link that it makes for a file. -->
    <xsl:text>\makeatletter&#10;</xsl:text>
    <xsl:text>\newcommand{\jetosurl}{\hyper@normalise\jetosurl@}&#10;</xsl:text>
    <xsl:text>\newcommand{\jetosurl@}[2]{\hyper@linkurl{#2}{#1}}&#10;</xsl:text>
    <xsl:text>\makeatother&#10;</xsl:text>
    <xsl:text>\begin{document}&#10;</xsl:text>
  </xsl:param>
  <!-- The Traces To field of a requirement: ragged right, its
       identifiers in bold. -->
  <xsl:template match="formalpara[title='Traces To:']">
    <xsl:text>{\raggedright&#10;</xsl:text>
    <xsl:if test="not(starts-with(normalize-space(para),
                  'Not applicable'))">
      <xsl:text>\bfseries&#10;</xsl:text>
    </xsl:if>
    <xsl:apply-imports/>
    <xsl:text>\par}&#10;</xsl:text>
  </xsl:template>
  <!-- An SRQ identifier (the title of a requirement): dark red. -->
  <xsl:template match="phrase[@role='srq']">
    <xsl:text>\textcolor{jetossrq}{</xsl:text>
    <xsl:apply-templates/>
    <xsl:text>}</xsl:text>
  </xsl:template>
  <!-- The list of the HLRs and their documents, written by make (the
       absolute path of build/docs/<book>/hlrdocs.xml):
       <hlrs><h id="HLRQ_..." d="kernel_SRD"/>...</hlrs>, d being the
       component (kernel, csp_arm64, libc, ...) followed by _SRD (the
       document, without .pdf). -->
  <xsl:param name="jetos.hlrdocs"/>
  <xsl:variable name="jetos.hlrs"
                select="document($jetos.hlrdocs)/hlrs/h"/>
  <!-- The HLRs of a Traces To field (identifiers separated by white
       space, unless it is "Not applicable"): each on a line of its own,
       like the items of a list. -->
  <xsl:template match="formalpara[title='Traces To:']/para[not(
                       starts-with(normalize-space(.), 'Not applicable'))]
                       /text()">
    <xsl:call-template name="jetos.hlrs">
      <xsl:with-param name="ids" select="concat(normalize-space(.), ' ')"/>
    </xsl:call-template>
  </xsl:template>
  <!-- The identifiers of $ids (each followed by a space): dark green,
       bold, each a link to the HLR in its document, next to this one in
       build/docs/ (plain text if the list doesn't have it: make docs-trace
       reports it). -->
  <xsl:template name="jetos.hlrs">
    <xsl:param name="ids"/>
    <xsl:variable name="id" select="substring-before($ids, ' ')"/>
    <xsl:if test="$id != ''">
      <xsl:variable name="doc" select="$jetos.hlrs[@id = $id]/@d"/>
      <xsl:text>\newline\hspace*{1.5em}</xsl:text>
      <xsl:if test="$doc">
        <xsl:value-of select="concat('\href{', $doc, '.pdf\#', $id, '}')"/>
      </xsl:if>
      <xsl:text>{\textcolor{jetoshlr}{\textbf{</xsl:text>
      <!-- Identifiers have only capitals, digits and underscores. -->
      <xsl:call-template name="jetos.underscores">
        <xsl:with-param name="s" select="$id"/>
      </xsl:call-template>
      <xsl:text>}}}</xsl:text>
      <xsl:call-template name="jetos.hlrs">
        <xsl:with-param name="ids" select="substring-after($ids, ' ')"/>
      </xsl:call-template>
    </xsl:if>
  </xsl:template>
  <!-- The FACE matrix (jetos/kernel/docs/FACE/matrix.xml): the title of a
       section is on the same page as the first rows of its table. \Needspace
       begins a new page only if there is less room. \needspace isn't exact: it
       can also do so when the table has begun, and then the header of the table
       is there twice. -->
  <xsl:template match="section[informaltable[@role='matrix']]">
    <xsl:text>&#10;\Needspace{17\baselineskip}&#10;</xsl:text>
    <xsl:apply-imports/>
  </xsl:template>
  <!-- The address of the FACE Technical Standard: FACE_STANDARD in
       misc/make/docs.mk. -->
  <xsl:param name="jetos.facestandard"/>
  <!-- How many pages its PDF has in front of the page 1. -->
  <xsl:variable name="jetos.facefront" select="22"/>
  <!-- The list of its approved corrections, at the one with the number that
       follows. -->
  <xsl:variable name="jetos.facecorrections">
    <xsl:text>https://ticketing.facesoftware.org/</xsl:text>
    <xsl:text>face_published_approved_corrections.php</xsl:text>
    <xsl:text>\#:~:text=PR/CR\%20</xsl:text>
  </xsl:variable>
  <!-- The title of the first column: a link to what the numbers mean. -->
  <xsl:template match="informaltable[@role='matrix']//thead//link">
    <xsl:value-of select="concat('\hyperlink{', @linkend,
                                 '}{\textcolor{jetoslink}{', ., '}}')"/>
  </xsl:template>
  <!-- The numbers of a row, and behind them the page of the standard. -->
  <xsl:template match="informaltable[@role='matrix']//tbody/row/
                       entry[1]/text()">
    <xsl:call-template name="jetos.rows">
      <xsl:with-param name="words" select="concat(normalize-space(.), ' ')"/>
      <xsl:with-param name="page"
                      select="following-sibling::phrase[@role='page'][1]"/>
    </xsl:call-template>
  </xsl:template>
  <xsl:template match="informaltable[@role='matrix']//phrase[@role='page']">
    <xsl:text>{\footnotesize p.~</xsl:text>
    <xsl:value-of select="."/>
    <xsl:text>}</xsl:text>
  </xsl:template>
  <!-- $words (each followed by a space), of which each number of a row is a
       link: to $page of the standard, or without a page to the approved
       correction that the number names (AC748A: 748). -->
  <xsl:template name="jetos.rows">
    <xsl:param name="words"/>
    <xsl:param name="page"/>
    <xsl:variable name="word" select="substring-before($words, ' ')"/>
    <xsl:variable name="rest" select="substring-after($words, ' ')"/>
    <xsl:variable name="number" select="translate($word, ',', '')"/>
    <xsl:if test="$number != ''">
      <xsl:text>\jetosurl{</xsl:text>
      <xsl:choose>
        <xsl:when test="starts-with($number, 'AC')">
          <xsl:value-of select="$jetos.facecorrections"/>
          <xsl:value-of select="translate($number,
                                'ABCDEFGHIJKLMNOPQRSTUVWXYZ', '')"/>
        </xsl:when>
        <xsl:otherwise>
          <xsl:value-of select="concat($jetos.facestandard, '\#page=',
                                       $page + $jetos.facefront)"/>
        </xsl:otherwise>
      </xsl:choose>
      <xsl:value-of select="concat('}{\textcolor{jetoslink}{', $number, '}}')"/>
    </xsl:if>
    <xsl:if test="contains($word, ',')">
      <xsl:text>,</xsl:text>
    </xsl:if>
    <xsl:text> </xsl:text>
    <xsl:if test="$rest != ''">
      <xsl:call-template name="jetos.rows">
        <xsl:with-param name="words" select="$rest"/>
        <xsl:with-param name="page" select="$page"/>
      </xsl:call-template>
    </xsl:if>
  </xsl:template>
  <!-- The paragraphs that show that a row is met, each with its name in
       front. -->
  <xsl:template match="informaltable[@role='matrix']//para[@role='srqs']">
    <xsl:text>&#10;&#10;\textbf{Requirements:} </xsl:text>
    <xsl:call-template name="jetos.srqs">
      <xsl:with-param name="ids" select="concat(normalize-space(.), ' ')"/>
    </xsl:call-template>
  </xsl:template>
  <xsl:template match="informaltable[@role='matrix']//para[@role='config']">
    <xsl:text>&#10;&#10;\textbf{Configuration:} </xsl:text>
    <xsl:apply-templates/>
  </xsl:template>
  <xsl:template match="informaltable[@role='matrix']//para[@role='tests']">
    <xsl:text>&#10;&#10;\textbf{Tests:} </xsl:text>
    <xsl:call-template name="jetos.names">
      <xsl:with-param name="names" select="concat(normalize-space(.), ' ')"/>
    </xsl:call-template>
  </xsl:template>
  <xsl:template match="informaltable[@role='matrix']//para[@role='suite']">
    <xsl:text>&#10;&#10;\textbf{FACE suite:} </xsl:text>
    <xsl:apply-templates/>
  </xsl:template>
  <xsl:template match="informaltable[@role='matrix']//para[@role='documents']">
    <xsl:text>&#10;&#10;\textbf{Documents:} </xsl:text>
    <xsl:apply-templates/>
  </xsl:template>
  <!-- The state of a row: green, brown or red. -->
  <xsl:template match="informaltable[@role='matrix']//entry/text()[
                       normalize-space(.) = 'met']">
    <xsl:text>\textcolor{jetoshlr}{met}</xsl:text>
  </xsl:template>
  <xsl:template match="informaltable[@role='matrix']//entry/text()[
                       normalize-space(.) = 'partly']">
    <xsl:text>\textcolor{jetospartly}{partly}</xsl:text>
  </xsl:template>
  <xsl:template match="informaltable[@role='matrix']//entry/text()[
                       normalize-space(.) = 'open']">
    <xsl:text>\textcolor{jetossrq}{\textbf{open}}</xsl:text>
  </xsl:template>
  <!-- The SRQs of $ids (each followed by a space): dark red, separated by
       commas, each a link to the requirement in its book, next to this
       document in build/docs/. -->
  <xsl:template name="jetos.srqs">
    <xsl:param name="ids"/>
    <xsl:variable name="id" select="substring-before($ids, ' ')"/>
    <xsl:variable name="rest" select="substring-after($ids, ' ')"/>
    <xsl:variable name="book">
      <xsl:choose>
        <xsl:when test="starts-with($id, 'SRQ_LIBC_')">Libc_SRQs</xsl:when>
        <xsl:when test="starts-with($id, 'SRQ_LIBM_')">Libm_SRQs</xsl:when>
        <xsl:otherwise>JetOS_SRQs</xsl:otherwise>
      </xsl:choose>
    </xsl:variable>
    <xsl:value-of select="concat('\href{', $book, '.pdf\#', $id, '}')"/>
    <xsl:text>{\textcolor{jetossrq}{</xsl:text>
    <xsl:call-template name="jetos.underscores">
      <xsl:with-param name="s" select="$id"/>
    </xsl:call-template>
    <xsl:text>}}</xsl:text>
    <xsl:if test="$rest != ''">
      <xsl:text>, </xsl:text>
      <xsl:call-template name="jetos.srqs">
        <xsl:with-param name="ids" select="$rest"/>
      </xsl:call-template>
    </xsl:if>
  </xsl:template>
  <!-- The names of $names (each followed by a space), separated by commas. -->
  <xsl:template name="jetos.names">
    <xsl:param name="names"/>
    <xsl:variable name="rest" select="substring-after($names, ' ')"/>
    <xsl:text>\texttt{</xsl:text>
    <xsl:value-of select="substring-before($names, ' ')"/>
    <xsl:text>}</xsl:text>
    <xsl:if test="$rest != ''">
      <xsl:text>, </xsl:text>
      <xsl:call-template name="jetos.names">
        <xsl:with-param name="names" select="$rest"/>
      </xsl:call-template>
    </xsl:if>
  </xsl:template>
  <!-- $s with each underscore written \_ for LaTeX. -->
  <xsl:template name="jetos.underscores">
    <xsl:param name="s"/>
    <xsl:choose>
      <xsl:when test="contains($s, '_')">
        <xsl:value-of select="concat(substring-before($s, '_'), '\_')"/>
        <xsl:call-template name="jetos.underscores">
          <xsl:with-param name="s" select="substring-after($s, '_')"/>
        </xsl:call-template>
      </xsl:when>
      <xsl:otherwise>
        <xsl:value-of select="$s"/>
      </xsl:otherwise>
    </xsl:choose>
  </xsl:template>
</xsl:stylesheet>
