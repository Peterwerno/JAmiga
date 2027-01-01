<%@ page contentType="text/html; charset=ISO-8859-1" pageEncoding="ISO-8859-1" import="java.util.Date" %><%@ taglib prefix="j" tagdir="/WEB-INF/tags" %><%
  // Diese Seite wird beim ersten Aufruf auf dem Amiga uebersetzt.
  // Aendere sie mit einem Editor und lade sie im Browser neu.
  Integer n = (Integer) session.getAttribute("n");
  n = n == null ? 1 : n + 1;
  session.setAttribute("n", n);
  Runtime r = Runtime.getRuntime();
  long frei = r.freeMemory() / 1024;
%><html>
<head><title>Tomcat auf dem Amiga</title></head>
<body bgcolor="#ffffff">
<h1>Hallo vom Amiga!</h1>
<p>Diese Seite kommt von <b><%= application.getServerInfo() %></b>.</p>
<table border="1" cellpadding="4">
<j:zeile name="System" wert='<%= System.getProperty("os.name") + " " + System.getProperty("os.version") + ", " + System.getProperty("os.arch") %>'/>
<j:zeile name="Java" wert='<%= System.getProperty("java.version") + ", " + System.getProperty("java.vm.name") + " " + System.getProperty("java.vm.version") %>'/>
<j:zeile name="Uhrzeit" wert='<%= new Date().toString() %>'/>
<j:zeile name="Speicher" wert='<%= frei + " KB frei" %>'/>
<j:zeile name="Deine Besuche" wert="${n}"/>
</table>
<p><a href="index.jsp">Neu laden</a> | <a href="/">Startseite von Tomcat</a> |
<a href="/examples/servlets/">Servlets</a> | <a href="/examples/jsp/">JSP</a></p>
</body>
</html>
