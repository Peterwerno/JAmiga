#ifndef JAVA_UTIL_H
#define JAVA_UTIL_H


#define JAVA_LOCALE_CANADA		1
#define JAVA_LOCALE_CANADAFR	2
#define JAVA_LOCALE_CHINA		3
#define JAVA_LOCALE_CHINESE	4
#define JAVA_LOCALE_ENGLISH	5
#define JAVA_LOCALE_FRANCE		6
#define JAVA_LOCALE_GERMAN		7
#define JAVA_LOCALE_GERMANY	8
#define JAVA_LOCALE_ITALIAN	9
#define JAVA_LOCALE_ITALY		10
#define JAVA_LOCALE_JAPAN		11
#define JAVA_LOCALE_JAPANESE	12
#define JAVA_LOCALE_KOREA		13
#define JAVA_LOCALE_KOREAN		14
#define JAVA_LOCALE_PRC			15
#define JAVA_LOCALE_SIMPLIFIEDCHINESE	16
#define JAVA_LOCALE_TAIWAN		17
#define JAVA_LOCALE_TRADITIONALCHINESE	18
#define JAVA_LOCALE_UK			19
#define JAVA_LOCALE_US			20

class JLocale : public Java {
protected:
	// USE <localeid> when constructing ....
public:
	JLocale();
	virtual ~JLocale();	
	
	virtual unsigned long runMethod(char *methodName, Frame *callerFrame);
};

#endif