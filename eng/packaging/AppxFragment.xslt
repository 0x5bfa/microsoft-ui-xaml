<!-- Copyright (c) Microsoft Corporation. Licensed under the MIT License. -->
<xsl:stylesheet version="1.0" xmlns:xsl="http://www.w3.org/1999/XSL/Transform"
                xmlns:appx="http://schemas.microsoft.com/appx/manifest/foundation/windows10"
                xmlns="http://schemas.microsoft.com/appx/manifest/foundation/windows10"
                exclude-result-prefixes="appx">
  <xsl:output method="xml" encoding="utf-8" indent="yes" />
  <xsl:template match="/appx:Data">
    <Fragment>
      <Extensions>
        <xsl:copy-of select="appx:Extension" />
      </Extensions>
    </Fragment>
  </xsl:template>
</xsl:stylesheet>
