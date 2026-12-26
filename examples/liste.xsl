<?xml version="1.0"?>
<!-- buecher.xml as a list for the Shell, the oldest book first -->
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
  <xsl:output method="text" encoding="ISO-8859-1"/>
  <xsl:decimal-format decimal-separator="," grouping-separator="."/>

  <xsl:template match="/regal">
    <xsl:for-each select="buch">
      <xsl:sort select="jahr" data-type="number"/>
      <xsl:number value="position()" format="1. "/>
      <xsl:apply-templates select="autor"/>
      <xsl:value-of select="concat(': ', titel, ' (', jahr, ')')"/>
      <xsl:if test="@sprache != 'de'"> [<xsl:value-of select="@sprache"/>]</xsl:if>
      <xsl:text>&#10;</xsl:text>
    </xsl:for-each>
    <xsl:value-of select="count(buch)"/> Bücher, zusammen <xsl:value-of select="format-number(sum(buch/preis), '#.##0,00')"/> EUR
</xsl:template>

  <xsl:template match="autor">
    <xsl:if test="position() > 1"> und </xsl:if>
    <xsl:value-of select="."/>
  </xsl:template>
</xsl:stylesheet>
