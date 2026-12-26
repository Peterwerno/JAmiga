<?xml version="1.0"?>
<!-- buecher.xml as a web page -->
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform">
  <xsl:output method="html" encoding="ISO-8859-1" indent="yes"/>

  <xsl:template match="/regal">
    <html>
      <head><title>Mein Bücherregal</title></head>
      <body>
        <h1>Mein Bücherregal</h1>
        <table border="1">
          <tr><th>Titel</th><th>Autor</th><th>Jahr</th></tr>
          <xsl:apply-templates select="buch">
            <xsl:sort select="titel"/>
          </xsl:apply-templates>
        </table>
      </body>
    </html>
  </xsl:template>

  <xsl:template match="buch">
    <tr>
      <td><xsl:value-of select="titel"/></td>
      <td>
        <xsl:for-each select="autor">
          <xsl:if test="position() > 1"><br/></xsl:if>
          <xsl:value-of select="."/>
        </xsl:for-each>
      </td>
      <td align="right"><xsl:value-of select="jahr"/></td>
    </tr>
  </xsl:template>
</xsl:stylesheet>
