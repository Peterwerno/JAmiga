/*
 * Main.java - starts the Eclipse compiler ECJ for JAmiga's javac command
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 */
package de.jamiga.javac;

import java.io.File;
import java.io.IOException;
import java.io.PrintWriter;
import java.util.Hashtable;
import java.util.Locale;
import java.util.StringTokenizer;
import java.util.zip.ZipFile;

import org.eclipse.jdt.core.compiler.IProblem;
import org.eclipse.jdt.core.compiler.InvalidInputException;
import org.eclipse.jdt.internal.compiler.CompilationResult;
import org.eclipse.jdt.internal.compiler.ICompilerRequestor;
import org.eclipse.jdt.internal.compiler.IProblemFactory;
import org.eclipse.jdt.internal.compiler.batch.ClasspathJar;
import org.eclipse.jdt.internal.compiler.batch.FileSystem;
import org.eclipse.jdt.internal.compiler.classfmt.ClassFileReader;
import org.eclipse.jdt.internal.compiler.classfmt.ClassFormatException;
import org.eclipse.jdt.internal.compiler.env.NameEnvironmentAnswer;

import de.jamiga.io.Resources;

/**
 * Usage: Main &lt;library&gt; &lt;arguments of ECJ&gt;
 *
 * The library is the drawer with classes.zip, swing.zip and extra.zip, ""
 * for the current one, or "-" if the arguments have a -bootclasspath of their own.
 * The VM has opened classes.zip already and finds an entry at once, so its
 * classes are taken from there. ECJ would read the whole directories of
 * all files first, which takes about 20 seconds on an A1200.
 */
public final class Main extends org.eclipse.jdt.internal.compiler.batch.Main
{
  /** Path of classes.zip in the class path of ECJ, or null */
  private final String library;
  /** What ended the compiler before its time */
  private Throwable failure;
  private boolean wrongUsage;

  private Main(String library)
  {
    super(new PrintWriter(System.out), new PrintWriter(System.err), false);
    this.library = library;
  }

  public FileSystem getLibraryAccess()
  {
    String encoding = (String) options.get("org.eclipse.jdt.core.encoding");
    if ("".equals(encoding))
      encoding = null;
    return new Classes(classpaths, filenames, encoding);
  }

  /** ECJ would end without a word after an Error like OutOfMemoryError */
  public void performCompilation() throws InvalidInputException
  {
    try
      {
        super.performCompilation();
      }
    catch (InvalidInputException e)
      {
        throw e;
      }
    catch (Throwable e)
      {
        failure = e;
      }
  }

  /** Called for wrong arguments; javac has a list of its own */
  public void printUsage()
  {
    wrongUsage = true;
  }

  /** The return code for the command */
  private int run(String[] args)
  {
    boolean good = compile(args);
    if (failure != null)
      {
        // Without memory the VM cannot load classes either
        if (failure instanceof OutOfMemoryError || failure instanceof ClassNotFoundException
            || failure instanceof NoClassDefFoundError)
          System.err.println("javac: not enough free memory for this program");
        if (!(failure instanceof OutOfMemoryError || failure instanceof ClassNotFoundException))
          failure.printStackTrace();
      }
    return good && failure == null && !wrongUsage ? 0 : 10;
  }

  public IProblemFactory getProblemFactory()
  {
    return new Problems();
  }

  /**
   * Errors as Sun's javac prints them, which editors and IDEs understand
   * ("Hallo.java:3: message", the line, and a "^" below the place).
   */
  public ICompilerRequestor getBatchRequestor()
  {
    return new ICompilerRequestor()
      {
        public void acceptResult(CompilationResult result)
        {
          if (result.lineSeparatorPositions != null)
            lineCount += result.lineSeparatorPositions.length;
          if (result.hasProblems() || result.hasTasks())
            {
              char[] source = result.compilationUnit == null ? null : result.compilationUnit.getContents();
              IProblem[] problems = result.getAllProblems();
              for (int i = 0; i < problems.length; i++)
                if (problems[i] != null)
                  print(problems[i], source);
              err.flush();
            }
          outputClassFiles(result);
        }
      };
  }

  private void print(IProblem problem, char[] source)
  {
    globalProblemsCount++;
    if (problem.isError())
      globalErrorsCount++;
    else
      globalWarningsCount++;
    String file = new String(problem.getOriginatingFileName());
    // (tools/javac.c gives "Work:x" as "Work:./x" to ECJ)
    int dot = file.indexOf(":./");
    if (dot > 0)
      file = file.substring(0, dot + 1) + file.substring(dot + 3);
    err.println(file + ":" + problem.getSourceLineNumber() + ": "
                + (problem.isError() ? "" : "warning: ") + problem.getMessage());
    int at = problem.getSourceStart();
    if (source == null || at < 0 || at >= source.length)
      return;
    int start = at, end = at;
    while (start > 0 && source[start - 1] != '\n' && source[start - 1] != '\r')
      start--;
    while (end < source.length && source[end] != '\n' && source[end] != '\r')
      end++;
    err.println(new String(source, start, end - start));
    StringBuffer mark = new StringBuffer();
    for (int i = start; i < at; i++)
      mark.append(source[i] == '\t' ? '\t' : ' ');
    err.println(mark.append('^'));
  }

  /**
   * ECJ reads the texts of all its messages at the start (8 seconds on an
   * A1200). A source without mistakes needs none of them.
   */
  private final class Problems implements IProblemFactory
  {
    private IProblemFactory factory;

    private IProblemFactory factory()
    {
      if (factory == null)
        factory = Main.super.getProblemFactory();
      return factory;
    }

    public IProblem createProblem(char[] file, int id, String[] arguments, String[] messageArguments,
                                  int severity, int start, int end, int line)
    {
      return factory().createProblem(file, id, arguments, messageArguments, severity, start, end, line);
    }

    public Locale getLocale()
    {
      return Locale.getDefault();
    }

    public String getLocalizedMessage(int id, String[] arguments)
    {
      return factory().getLocalizedMessage(id, arguments);
    }
  }

  /** The class path; the constructor of FileSystem calls getClasspathJar() */
  private final class Classes extends FileSystem
  {
    Classes(String[] paths, String[] files, String encoding)
    {
      super(paths, files, encoding);
    }

    public ClasspathJar getClasspathJar(File file) throws IOException
    {
      if (library != null && file.getPath().equals(library))
        return new Library();
      return super.getClasspathJar(file);
    }
  }

  /** The class library of the running VM: classes.zip with swing.zip and extra.zip */
  private static final class Library extends ClasspathJar
  {
    /** The entry of classes.zip with the names of all packages */
    static final String PACKAGES = "JAMIGA.PKG";

    private final Hashtable packages = new Hashtable(301);

    Library() throws IOException
    {
      super((ZipFile) null, false);
      byte[] names = Resources.read(PACKAGES);
      if (names == null)
        throw new IOException("no " + PACKAGES + " in classes.zip");
      StringTokenizer lines = new StringTokenizer(new String(names, 0), "\n");
      while (lines.hasMoreTokens())
        {
          String name = lines.nextToken();
          packages.put(name, name);
        }
    }

    public boolean isPackage(String name)
    {
      return packages.containsKey(name);
    }

    public NameEnvironmentAnswer findClass(char[] typeName, String packageName, String fileName)
    {
      if (!isPackage(packageName))
        return null;
      byte[] data = Resources.read(fileName);
      if (data == null)
        return null;
      try
        {
          return new NameEnvironmentAnswer(new ClassFileReader(data, fileName.toCharArray()));
        }
      catch (ClassFormatException e)
        {
          return null;
        }
    }

    public void reset()
    {
    }

    public String toString()
    {
      return "Library of JAmiga";
    }
  }

  public static void main(String[] args)
  {
    String library = null;
    String[] rest;
    if (args[0].equals("-"))
      {
        rest = new String[args.length - 1];
        System.arraycopy(args, 1, rest, 0, rest.length);
      }
    else
      {
        library = new File(args[0] + "classes.zip").getPath();
        rest = new String[args.length + 1];
        rest[0] = "-bootclasspath";
        rest[1] = library;
        System.arraycopy(args, 1, rest, 2, args.length - 1);
      }
    System.exit(new Main(library).run(rest));
  }
}
