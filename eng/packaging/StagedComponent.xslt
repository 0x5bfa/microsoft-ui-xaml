<!-- Copyright (c) Microsoft Corporation. Licensed under the MIT License. -->
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
                xmlns:nuspec="http://schemas.microsoft.com/packaging/2013/05/nuspec.xsd"
                xmlns="http://schemas.microsoft.com/packaging/2013/05/nuspec.xsd"
                exclude-result-prefixes="nuspec">
  <xsl:output method="xml" encoding="utf-8" indent="yes" />
  <xsl:template match="/nuspec:package">
    <package>
      <xsl:apply-templates select="nuspec:metadata" />
      <files>
        <file src="**\*" target="" />
      </files>
    </package>
  </xsl:template>
  <xsl:template match="nuspec:metadata | nuspec:dependencies">
    <xsl:copy>
      <xsl:apply-templates select="*" />
    </xsl:copy>
  </xsl:template>
  <xsl:template match="nuspec:dependencies/nuspec:group[not(@targetFramework)]">
    <xsl:copy-of select="." />
    <group targetFramework="native">
      <xsl:copy-of select="*" />
    </group>
    <group targetFramework="net6.0-windows10.0.17763.0">
      <xsl:copy-of select="*" />
    </group>
    <group targetFramework="net10.0-windows10.0.26100">
      <xsl:copy-of select="*" />
    </group>
  </xsl:template>
  <xsl:template match="*">
    <xsl:copy-of select="." />
  </xsl:template>
</xsl:stylesheet>
