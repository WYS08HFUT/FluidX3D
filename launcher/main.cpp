#include <QApplication>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QProcess>
#include <QProcessEnvironment>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>
#include <QWidget>

#include <QDir>

struct CaseInfo {
	QString name;
	QString requiredMacroText;
	QStringList macros;
	QStringList stlFiles;
};

static QStringList knownMacros() {
	return {
		"D2Q9","D3Q15","D3Q19","D3Q27","SRT","TRT",
		"FP16S","FP16C","BENCHMARK","VOLUME_FORCE","FORCE_FIELD",
		"EQUILIBRIUM_BOUNDARIES","MOVING_BOUNDARIES","SURFACE",
		"TEMPERATURE","SUBGRID","PARTICLES","INTERACTIVE_GRAPHICS",
		"INTERACTIVE_GRAPHICS_ASCII","GRAPHICS"
	};
}

static CaseInfo caseConfig(const QString& name, const QString& requiredMacroText) {
	CaseInfo config{name,requiredMacroText,{},{}};
	const QString n=name.toLower();
	auto add=[&](const QStringList& macros, const QStringList& stlFiles={}) {
		config.macros=macros;
		config.stlFiles=stlFiles;
	};
	if(n=="benchmark") add({"BENCHMARK","FP16S"}); // BENCHMARK undefines INTERACTIVE_GRAPHICS; FP16S keeps the default benchmark speed
	else if(n=="3d taylor-green vortices") add({"INTERACTIVE_GRAPHICS"});
	else if(n=="2d taylor-green vortices (use d2q9)") add({"D2Q9","FP16S","INTERACTIVE_GRAPHICS"});
	else if(n=="poiseuille flow validation") add({"VOLUME_FORCE"});
	else if(n=="stokes drag validation") add({"FORCE_FIELD","EQUILIBRIUM_BOUNDARIES"});
	else if(n=="cylinder in rectangular duct") add({"VOLUME_FORCE","INTERACTIVE_GRAPHICS"});
	else if(n=="taylor-couette flow") add({"MOVING_BOUNDARIES","INTERACTIVE_GRAPHICS"});
	else if(n=="lid-driven cavity") add({"MOVING_BOUNDARIES","INTERACTIVE_GRAPHICS"});
	else if(n=="2d karman vortex street") add({"D2Q9","FP16S","EQUILIBRIUM_BOUNDARIES","INTERACTIVE_GRAPHICS"});
	else if(n=="particle test") add({"VOLUME_FORCE","FORCE_FIELD","MOVING_BOUNDARIES","PARTICLES","INTERACTIVE_GRAPHICS"});
	else if(n=="delta wing") add({"FP16S","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"}); // no STL: geometry is built from triangles
	else if(n=="nasa common research model") add({"FP16C","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"});
	else if(n=="concorde") add({"FP16S","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"},{"concord_cut_large.stl"});
	else if(n=="boeing 747") add({"FP16S","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"},{"techtris_airplane.stl"});
	else if(n=="star wars x-wing") add({"FP16S","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"},{"X-Wing.stl"});
	else if(n=="star wars tie fighter") add({"FP16S","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"},{"DWG_Tie_Fighter_Assembled_02.stl"});
	else if(n=="radial fan") add({"FP16S","MOVING_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"},{"FAN_Solid_Bottom.stl"});
	else if(n=="electric ducted fan (edf)") add({"FP16S","EQUILIBRIUM_BOUNDARIES","MOVING_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"},{"edf_v39.stl","edf_v391.stl"});
	else if(n=="aerodynamics of a cow") add({"FP16S","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"},{"Cow_t.stl"});
	else if(n=="space shuttle") add({"FP16S","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"},{"Full_Shuttle.stl"});
	else if(n=="starship") add({"FP16S","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"},{"StarShipV2.stl"});
	else if(n=="ahmed body") add({"FP16C","FORCE_FIELD","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"});
	else if(n=="cessna 172 propeller aircraft") add({"FP16S","EQUILIBRIUM_BOUNDARIES","MOVING_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"});
	else if(n=="bell 222 helicopter") add({"FP16C","EQUILIBRIUM_BOUNDARIES","MOVING_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"},{"Bell-222-body.stl","Bell-222-main.stl","Bell-222-back.stl"});
	else if(n=="mercedes f1 w14 car") add({"FP16S","EQUILIBRIUM_BOUNDARIES","SUBGRID","INTERACTIVE_GRAPHICS"});
	else if(n=="hydraulic jump") add({"FP16S","VOLUME_FORCE","EQUILIBRIUM_BOUNDARIES","MOVING_BOUNDARIES","SURFACE","SUBGRID","INTERACTIVE_GRAPHICS"});
	else if(n=="dam break") add({"FP16S","VOLUME_FORCE","SURFACE","INTERACTIVE_GRAPHICS"});
	else if(n=="liquid metal on a speaker") add({"FP16S","VOLUME_FORCE","MOVING_BOUNDARIES","SURFACE","INTERACTIVE_GRAPHICS"});
	else if(n=="breaking waves on beach") add({"FP16S","VOLUME_FORCE","EQUILIBRIUM_BOUNDARIES","SURFACE","INTERACTIVE_GRAPHICS"});
	else if(n=="river") add({"FP16S","VOLUME_FORCE","EQUILIBRIUM_BOUNDARIES","SURFACE","INTERACTIVE_GRAPHICS"});
	else if(n=="raindrop impact") add({"FP16C","VOLUME_FORCE","EQUILIBRIUM_BOUNDARIES","SURFACE","INTERACTIVE_GRAPHICS"});
	else if(n=="bursting bubble") add({"FP16C","VOLUME_FORCE","SURFACE","INTERACTIVE_GRAPHICS"});
	else if(n=="cube with changing gravity") add({"FP16S","VOLUME_FORCE","SURFACE","INTERACTIVE_GRAPHICS"});
	else if(n=="periodic faucet mass conservation test") add({"FP16S","VOLUME_FORCE","SURFACE","INTERACTIVE_GRAPHICS"});
	else if(n=="two colliding droplets in force field") add({"FP16S","VOLUME_FORCE","FORCE_FIELD","SURFACE","INTERACTIVE_GRAPHICS"});
	else if(n=="rayleigh-benard convection") add({"FP16S","VOLUME_FORCE","TEMPERATURE","INTERACTIVE_GRAPHICS"});
	else if(n=="thermal convection") add({"FP16S","VOLUME_FORCE","TEMPERATURE","INTERACTIVE_GRAPHICS"});
	else {
		QString text=requiredMacroText;
		const QString marker=QStringLiteral("required extensions in defines.hpp:");
		const qsizetype markerPos=text.indexOf(marker);
		if(markerPos>=0) text=text.mid(markerPos+marker.size());
		const QStringList known=knownMacros();
		for(const QString& entry: text.split(',',Qt::SkipEmptyParts)) {
			QString token=entry.trimmed();
			const QString optionalPrefix=QStringLiteral("optionally ");
			if(token.startsWith(optionalPrefix,Qt::CaseInsensitive)) token=token.mid(optionalPrefix.size()).trimmed();
			// For alternative lists such as "FP16S or FP16C", pick the first known macro.
			for(const QString& word: token.split(QRegularExpression("[^A-Za-z0-9_]+"),Qt::SkipEmptyParts)) {
				if(known.contains(word)) {
					if(!config.macros.contains(word)) config.macros.append(word);
					break;
				}
			}
		}
	}
	return config;
}

static QString readFile(const QString& path) {
	QFile file(path);
	if(!file.open(QIODevice::ReadOnly)) return {};
	return QString::fromUtf8(file.readAll()).replace("\r\n","\n").replace("\r","\n");
}

static bool writeFile(const QString& path, const QString& text) {
	QFile file(path);
	if(!file.open(QIODevice::WriteOnly|QIODevice::Truncate)) return false;
	QByteArray contents=text.toUtf8();
#ifdef Q_OS_WIN
	contents.replace("\r\n","\n");
	contents.replace("\n","\r\n");
#endif
	return file.write(contents) >= 0;
}

static QString runGit(const QString& root, const QString& path) {
	QProcess process;
	process.setWorkingDirectory(root);
	process.start("git", {"-c", "core.quotepath=false", "show", "HEAD:"+path});
	if(!process.waitForStarted(5000)||!process.waitForFinished(10000)) return {};
	if(process.exitStatus()!=QProcess::NormalExit||process.exitCode()!=0) return {};
	return QString::fromUtf8(process.readAllStandardOutput());
}

static QList<CaseInfo> parseCases(const QString& setup) {
	QList<CaseInfo> cases;
	const QRegularExpression lineRe("(?m)^[ \\t]*(?:/\\*)?void main_setup\\(\\)[ \\t]*\\{[^\\n]*$", QRegularExpression::MultilineOption);
	auto matches=lineRe.globalMatch(setup);
	while(matches.hasNext()) {
		const auto match=matches.next();
		const QString line=match.captured(0);
		QString name=line.section("//",1,1).section(";",0,0).trimmed();
		if(name.isEmpty()) continue;
		QString required;
		const qsizetype macroPos=line.indexOf("required extensions in defines.hpp:");
		if(macroPos>=0) required=line.mid(macroPos).trimmed();
		cases.append(caseConfig(name,required));
	}
	return cases;
}

static QStringList referencedStlFiles(const QString& setup, const QString& caseName) {
	QStringList files;
	const QStringList lines=setup.split('\n');
	qsizetype start=-1;
	for(qsizetype i=0;i<lines.size();++i) {
		if(!lines[i].contains("void main_setup()")) continue;
		if(lines[i].section("//",1,1).section(";",0,0).trimmed()==caseName) {
			start=i;
			break;
		}
	}
	if(start<0) return files;
	const QRegularExpression stlRe(QStringLiteral("(?:read_stl|voxelize_stl)\\([^\\n]*?\\.\\./stl/([^\"]+)\""));
	for(qsizetype i=start;i<lines.size();++i) {
		if(i>start&&lines[i].contains("void main_setup()")) break;
		QString line=lines[i];
		const qsizetype comment=line.indexOf("//");
		if(comment>=0) line=line.left(comment);
		auto matches=stlRe.globalMatch(line);
		while(matches.hasNext()) files.append(matches.next().captured(1));
	}
	files.removeDuplicates();
	return files;
}

static bool supportsStepOverride(const QString& setupReference, const QString& caseName) {
	const QStringList lines=setupReference.split('\n');
	QList<qsizetype> starts;
	for(qsizetype i=0;i<lines.size();++i) {
		if(lines[i].contains("void main_setup()",Qt::CaseSensitive)) starts.append(i);
	}
	for(qsizetype b=0;b<starts.size();++b) {
		const qsizetype start=starts[b];
		const qsizetype end=b+1<starts.size()?starts[b+1]:lines.size();
		const QString name=lines[start].section("//",1,1).section(";",0,0).trimmed();
		if(name!=caseName) continue;
		for(qsizetype i=start+1;i<end;++i) {
			if(QRegularExpression(R"(\b(?:ulong|uint)[ \t]+lbm_T[ \t]*=)").match(lines[i]).hasMatch()) return true;
		}
		return false;
	}
	return false;
}

static QString generatedSetup(const QString& setupReference, const CaseInfo& selected, const QString& totalSteps, bool* stepOverrideApplied) {
	if(stepOverrideApplied) *stepOverrideApplied=false;
	QStringList lines=setupReference.split('\n');
	QList<qsizetype> starts;
	for(qsizetype i=0;i<lines.size();++i) {
		if(lines[i].contains("void main_setup()",Qt::CaseSensitive)) starts.append(i);
	}
	for(qsizetype b=0;b<starts.size();++b) {
		const qsizetype start=starts[b];
		const qsizetype end=(b+1<starts.size()?starts[b+1]:lines.size());
		QString& declaration=lines[start];
		QString name=declaration.section("//",1,1).section(";",0,0).trimmed();
		if(name==selected.name) {
			declaration.remove(QRegularExpression("^\\s*/\\*"));
			// Keep the trailing "/**/" of the selected case: as an empty comment it is harmless
			// and it keeps the block delimiters intact if the launcher is interrupted.
			if(!totalSteps.isEmpty()) {
				const QRegularExpression totalRe(R"(^[ \t]*const[ \t]+(?:ulong|uint)[ \t]+lbm_T[ \t]*=[ \t]*[^;]+;)");
				for(qsizetype i=start;i<end;++i) {
					if(totalRe.match(lines[i]).hasMatch()) {
						lines[i]=QString("\tconst ulong lbm_T = %1ull;").arg(totalSteps);
						if(stepOverrideApplied) *stepOverrideApplied=true;
						break;
					}
				}
			}
		} else {
			if(!declaration.trimmed().startsWith("/*")) {
				const qsizetype indent=declaration.indexOf(QRegularExpression("\\S"));
				declaration.insert(qMax<qsizetype>(indent,0),"/*");
			}
		}
	}
	return lines.join('\n');
}

static bool hasOnlySelectedSetup(const QString& setup, const QString& selectedName) {
	const QRegularExpression declarationRe("(?m)^[ \\t]*(?:/\\*)?void main_setup\\(\\)[ \\t]*\\{[^\\n]*$");
	auto declarations=declarationRe.globalMatch(setup);
	QStringList activeNames;
	while(declarations.hasNext()) {
		const QString line=declarations.next().captured(0).trimmed();
		if(line.startsWith("/*")) continue;
		activeNames.append(line.section("//",1,1).section(";",0,0).trimmed());
	}
	return activeNames.size()==1&&activeNames.first()==selectedName;
}

static QString setMacro(QString text, const QString& macro, bool active) {
	// Only horizontal whitespace is allowed here. Using \s would let the line anchor
	// consume newlines and merge unrelated lines of defines.hpp.
	// Also replace only the first occurrence: defines.hpp contains derived definitions
	// later (e.g. #define GRAPHICS inside #ifdef INTERACTIVE_GRAPHICS) that must stay intact.
	const QRegularExpression re(
		"(?m)^[ \\t]*(//)?[ \\t]*#define[ \\t]+"+QRegularExpression::escape(macro)+"(?=[ \\t]|$)");
	const QRegularExpressionMatch match=re.match(text);
	if(!match.hasMatch()) return text;
	text.replace(match.capturedStart(),match.capturedLength(),active ? "#define "+macro : "//#define "+macro);
	return text;
}

static bool isMacroEnabled(const QString& text, const QString& macro) {
	const QRegularExpression re(
		"(?m)^[ \\t]*(//)?[ \\t]*#define[ \\t]+"+QRegularExpression::escape(macro)+"(?=[ \\t]|$)");
	const QRegularExpressionMatch match=re.match(text);
	return match.hasMatch()&&match.captured(1).isEmpty();
}

static bool hasExpectedLatticeMacros(const QString& defines, const CaseInfo& selected) {
	const bool expectsD2Q9=selected.macros.contains("D2Q9");
	const bool d2q9Enabled=isMacroEnabled(defines,"D2Q9");
	const bool d3q19Enabled=isMacroEnabled(defines,"D3Q19");
	return d2q9Enabled==expectsD2Q9&&d2q9Enabled!=d3q19Enabled;
}

static QString generatedDefines(const QString& definesReference, const CaseInfo& selected) {
	QString text=definesReference;
	for(const QString& macro: knownMacros()) text=setMacro(text,macro,false);
	text=setMacro(text,"SRT",true);
	text=setMacro(text,"D3Q19",true);

	for(const QString& macro: selected.macros) {
		if(macro=="D2Q9") text=setMacro(text,"D3Q19",false);
		if(macro!="GRAPHICS") text=setMacro(text,macro,true);
	}
	if(selected.macros.contains("INTERACTIVE_GRAPHICS") &&
	   !selected.macros.contains("GRAPHICS")) {
		text=setMacro(text,"INTERACTIVE_GRAPHICS",true);
		text=setMacro(text,"GRAPHICS",false);
	}
	return text;
}

struct RunSettings {
	QString totalSteps;
	qulonglong saveInterval=1000ull;
	QString savePath;
};

class SettingsDialog: public QDialog {
public:
	SettingsDialog(const QString& caseName, const QString& defaultPath, const bool supportsTotalSteps, const RunSettings& current, QWidget* parent=nullptr): QDialog(parent) {
		setWindowTitle("Simulation Settings");
		auto* layout=new QVBoxLayout(this);
		auto* form=new QFormLayout();
		totalStepsEdit=new QLineEdit(current.totalSteps,this);
		totalStepsEdit->setPlaceholderText(supportsTotalSteps?"Blank keeps this case's default":"Not supported by this case");
		totalStepsEdit->setEnabled(supportsTotalSteps);
		totalStepsEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]*"),totalStepsEdit));
		saveIntervalEdit=new QLineEdit(QString::number(current.saveInterval),this);
		saveIntervalEdit->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]*"),saveIntervalEdit));
		savePathEdit=new QLineEdit(current.savePath.isEmpty()?defaultPath:current.savePath,this);
		auto* pathRow=new QWidget(this);
		auto* pathLayout=new QHBoxLayout(pathRow);
		pathLayout->setContentsMargins(0,0,0,0);
		auto* browseButton=new QPushButton("Browse...",pathRow);
		pathLayout->addWidget(savePathEdit,1);
		pathLayout->addWidget(browseButton);
		form->addRow("Total time steps:",totalStepsEdit);
		form->addRow("VTK save interval (steps):",saveIntervalEdit);
		form->addRow("VTK output directory:",pathRow);
		layout->addWidget(new QLabel("Case: "+caseName,this));
		layout->addLayout(form);
		auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,this);
		layout->addWidget(buttons);
		connect(browseButton,&QPushButton::clicked,this,[this]{
			const QString path=QFileDialog::getExistingDirectory(this,"Choose VTK output directory",savePathEdit->text());
			if(!path.isEmpty()) savePathEdit->setText(path);
		});
		connect(buttons,&QDialogButtonBox::accepted,this,&QDialog::accept);
		connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
	}

	RunSettings settings() const {
		RunSettings result;
		result.totalSteps=totalStepsEdit->text().trimmed();
		result.saveInterval=saveIntervalEdit->text().toULongLong();
		const QString path=savePathEdit->text().trimmed();
		result.savePath=path.isEmpty()?QString():QDir::cleanPath(QDir(path).absolutePath());
		return result;
	}

private:
	QLineEdit* totalStepsEdit=nullptr;
	QLineEdit* saveIntervalEdit=nullptr;
	QLineEdit* savePathEdit=nullptr;
};

class LauncherWindow: public QWidget {
	Q_OBJECT
public:
	LauncherWindow(QWidget* parent=nullptr): QWidget(parent), buildProcess(this), runProcess(this) {
		setWindowTitle("FluidX3D Case Launcher");
		resize(900,620);

		auto* layout=new QVBoxLayout(this);
		auto* top=new QHBoxLayout();
		top->addWidget(new QLabel("CFD case:",this));
		caseSelector=new QComboBox(this);
		top->addWidget(caseSelector,1);
		settingsButton=new QPushButton("Settings...",this);
		startButton=new QPushButton("Compile and Run",this);
		stopButton=new QPushButton("Stop",this);
		stopButton->setEnabled(false);
		top->addWidget(settingsButton);
		top->addWidget(startButton);
		top->addWidget(stopButton);
		layout->addLayout(top);

		auto* progressRow=new QHBoxLayout();
		progressRow->addWidget(new QLabel("Simulation progress:",this));
		progress=new QProgressBar(this);
		progress->setRange(0,100);
		progress->setValue(0);
		progress->setFormat("%p%");
		progressRow->addWidget(progress,1);
		layout->addLayout(progressRow);

		output=new QPlainTextEdit(this);
		output->setReadOnly(true);
		output->setLineWrapMode(QPlainTextEdit::NoWrap);
		layout->addWidget(output);

		const QFileInfo thisExe(QCoreApplication::applicationFilePath());
		QStringList candidates={QDir::currentPath(),thisExe.absoluteDir().absolutePath()};
		for(const QString& start:candidates) {
			QDir dir(start);
			for(int i=0;i<6;++i) {
				if(QFileInfo::exists(dir.absolutePath()+"/CMakeLists.txt") &&
				   QFileInfo::exists(dir.absolutePath()+"/src/setup.cpp") &&
				   QFileInfo::exists(dir.absolutePath()+"/src/defines.hpp")) {
					root=dir.canonicalPath();
					break;
				}
				if(!dir.cdUp()) break;
			}
			if(!root.isEmpty()) break;
		}
		if(root.isEmpty()) root=QDir::cleanPath(QDir::currentPath());

		setupPath=QDir::cleanPath(root+"/src/setup.cpp");
		definesPath=QDir::cleanPath(root+"/src/defines.hpp");
		// Use the working tree so uncommitted local case edits are honored. Only fall back to
		// HEAD if a file is missing or unreadable.
		setupReference=readFile(setupPath);
		definesReference=readFile(definesPath);
		if(setupReference.isEmpty()||definesReference.isEmpty()) {
			setupReference=runGit(root,"src/setup.cpp");
			definesReference=runGit(root,"src/defines.hpp");
		}
		for(const CaseInfo& c: parseCases(setupReference)) {
			caseSelector->addItem(c.name);
			cases.append(c);
		}
		if(cases.isEmpty()) QMessageBox::warning(this,"No cases","No main_setup cases found.");

		connect(startButton,&QPushButton::clicked,this,&LauncherWindow::start);
		connect(settingsButton,&QPushButton::clicked,this,&LauncherWindow::configureSelectedCase);
		connect(caseSelector,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{settingsConfigured=false;});
		connect(stopButton,&QPushButton::clicked,this,&LauncherWindow::stop);
		connect(&buildProcess,&QProcess::readyReadStandardOutput,this,&LauncherWindow::readBuildOutput);
		connect(&buildProcess,&QProcess::readyReadStandardError,this,&LauncherWindow::readBuildOutput);
		connect(&buildProcess,&QProcess::finished,this,&LauncherWindow::buildFinished);
		connect(&runProcess,&QProcess::readyReadStandardOutput,this,&LauncherWindow::readRunOutput);
		connect(&runProcess,&QProcess::readyReadStandardError,this,&LauncherWindow::readRunOutput);
		connect(&runProcess,&QProcess::finished,this,&LauncherWindow::runFinished);
		// FluidX3D calls wait()/std::cin.get() after errors and at the end of some setups on
		// Windows. Without an explicit stdin source the child blocks forever on an open pipe.
		buildProcess.setStandardInputFile(QProcess::nullDevice());
		runProcess.setStandardInputFile(QProcess::nullDevice());
		connect(&buildProcess,&QProcess::errorOccurred,this,[this](QProcess::ProcessError error){
			if(error==QProcess::FailedToStart) {
				failBuild((buildPhase==BuildPhase::Building?QStringLiteral("Build"):QStringLiteral("CMake configure"))+
					QStringLiteral(" could not be started: ")+buildProcess.errorString());
			}
		});
		connect(&runProcess,&QProcess::errorOccurred,this,[this](QProcess::ProcessError error){
			if(error==QProcess::FailedToStart) failRun(QStringLiteral("FluidX3D could not be started: ")+runProcess.errorString());
		});
	}

private:
	QString root;
	QString setupPath;
	QString definesPath;
	QString setupReference;
	QString definesReference;
	QString setupBackup;
	QString definesBackup;
	QString setupWritten;
	QString definesWritten;
	bool sourcesModified=false;
	QString totalStepsForRun;
	enum class BuildPhase { Idle, Configuring, Building };
	BuildPhase buildPhase=BuildPhase::Idle;
	RunSettings runSettings;
	QHash<QString,RunSettings> caseRunSettings;
	QString configuredCaseName;
	QString currentTerminalLine;
	bool pendingCarriageReturn=false;
	bool settingsConfigured=false;
	QList<CaseInfo> cases;
	QComboBox* caseSelector=nullptr;
	QPushButton* settingsButton=nullptr;
	QPushButton* startButton=nullptr;
	QPushButton* stopButton=nullptr;
	QProgressBar* progress=nullptr;
	QPlainTextEdit* output=nullptr;
	QProcess buildProcess;
	QProcess runProcess;

	void appendOutput(const QString& text) {
		if(text.isEmpty()) return;
		QTextCursor cursor=output->textCursor();
		cursor.movePosition(QTextCursor::End);
		QString pending;
		auto flush=[&] {
			if(!pending.isEmpty()) {
				cursor.insertText(pending);
				currentTerminalLine+=pending;
				pending.clear();
				const QRegularExpression percentRe(R"((\d{1,3})\s*%)");
				const auto match=percentRe.match(currentTerminalLine);
				if(match.hasMatch()) progress->setValue(qBound(0,match.captured(1).toInt(),100));
			}
		};
		auto clearCurrentLine=[&] {
			cursor.movePosition(QTextCursor::StartOfBlock);
			cursor.movePosition(QTextCursor::EndOfBlock,QTextCursor::KeepAnchor);
			cursor.removeSelectedText();
			cursor.movePosition(QTextCursor::StartOfBlock);
			currentTerminalLine.clear();
		};
		auto endCurrentLine=[&] {
			cursor.insertBlock();
			currentTerminalLine.clear();
		};
		qsizetype i=0;
		if(pendingCarriageReturn) {
			pendingCarriageReturn=false;
			if(!text.isEmpty()&&text[0]=='\n') {
				endCurrentLine();
				i=1;
			} else {
				clearCurrentLine();
			}
		}
		for(;i<text.size();++i) {
			const QChar ch=text[i];
			if(ch=='\r') {
				flush();
				if(i+1<text.size()) {
					if(text[i+1]=='\n') {
						endCurrentLine();
						++i;
					} else {
						clearCurrentLine();
					}
				} else {
					pendingCarriageReturn=true;
				}
			} else if(ch=='\n') {
				flush();
				endCurrentLine();
			} else {
				pending+=ch;
			}
		}
		flush();
		output->setTextCursor(cursor);
		output->ensureCursorVisible();
	}

	void readBuildOutput() {
		appendOutput(QString::fromLocal8Bit(buildProcess.readAllStandardOutput()));
		appendOutput(QString::fromLocal8Bit(buildProcess.readAllStandardError()));
	}

	void readRunOutput() {
		appendOutput(QString::fromLocal8Bit(runProcess.readAllStandardOutput()));
		appendOutput(QString::fromLocal8Bit(runProcess.readAllStandardError()));
	}

	void setBusy(const bool busy) {
		startButton->setEnabled(!busy);
		stopButton->setEnabled(busy);
		settingsButton->setEnabled(!busy);
		caseSelector->setEnabled(!busy);
	}

	void failBuild(const QString& message) {
		appendOutput("\n[Launcher] "+message+"\n");
		buildPhase=BuildPhase::Idle;
		restoreSources();
		setBusy(false);
	}

	void failRun(const QString& message) {
		appendOutput("\n[Launcher] "+message+"\n");
		restoreSources();
		setBusy(false);
	}

	bool restoreSources() {
		if(!sourcesModified) return true;
		const bool unchanged=readFile(setupPath)==setupWritten&&readFile(definesPath)==definesWritten;
		if(!unchanged) {
			appendOutput("\n[Launcher] Source files were modified externally while the launcher was running. "
				"They were not restored automatically; the original files are kept in build/launcher-backup/.\n");
			sourcesModified=false;
			setupBackup.clear();
			definesBackup.clear();
			setupWritten.clear();
			definesWritten.clear();
			return false;
		}
		const bool ok=writeFile(setupPath,setupBackup)&&writeFile(definesPath,definesBackup);
		if(!ok) {
			appendOutput("\n[Launcher] Failed to restore source files. The original files are kept in build/launcher-backup/.\n");
			return false;
		}
		appendOutput("\n[Launcher] Source files restored.\n");
		sourcesModified=false;
		setupBackup.clear();
		definesBackup.clear();
		setupWritten.clear();
		definesWritten.clear();
		return true;
	}

	void configureSelectedCase() {
		if(caseSelector->currentIndex()<0) return;
		const CaseInfo& selected=cases[caseSelector->currentIndex()];
		const QString defaultPath=QDir::cleanPath(root+"/export/"+selected.name.toLower().replace(QRegularExpression("[^a-z0-9]+"),"_"));
		if(configuredCaseName!=selected.name) {
			runSettings=caseRunSettings.value(selected.name,RunSettings{});
			if(runSettings.savePath.isEmpty()) runSettings.savePath=defaultPath;
		}
		SettingsDialog dialog(selected.name,defaultPath,supportsStepOverride(setupReference,selected.name),runSettings,this);
		if(dialog.exec()!=QDialog::Accepted) return;
		const RunSettings settings=dialog.settings();
		if(settings.saveInterval==0ull||settings.savePath.isEmpty()) {
			QMessageBox::warning(this,"Invalid settings","Save interval must be greater than zero and output directory cannot be empty.");
			return;
		}
		if(!settings.totalSteps.isEmpty()) {
			bool stepsOk=false;
			const qulonglong steps=settings.totalSteps.toULongLong(&stepsOk);
			if(!stepsOk||steps==0ull) {
				QMessageBox::warning(this,"Invalid settings","Total time steps must be a positive integer.");
				return;
			}
			if(!supportsStepOverride(setupReference,selected.name)) {
				QMessageBox::warning(this,"Unsupported setting","This case does not define an overridable lbm_T total step count.");
				return;
			}
		}
		runSettings=settings;
		caseRunSettings.insert(selected.name,settings);
		configuredCaseName=selected.name;
		settingsConfigured=true;
	}

	void start() {
		if(caseSelector->currentIndex()<0||buildPhase!=BuildPhase::Idle||runProcess.state()!=QProcess::NotRunning) return;
		const CaseInfo selected=cases[caseSelector->currentIndex()];
		if(!settingsConfigured||configuredCaseName!=selected.name) {
			configureSelectedCase();
			if(!settingsConfigured||configuredCaseName!=selected.name) return;
		}
		// Re-read in case the user edited the case files while the launcher was open.
		setupReference=readFile(setupPath);
		definesReference=readFile(definesPath);
		if(setupReference.isEmpty()||definesReference.isEmpty()) {
			QMessageBox::critical(this,"Source error","Could not read setup.cpp or defines.hpp.");
			return;
		}
		bool stepOverrideApplied=false;
		const QString generated=generatedSetup(setupReference,selected,runSettings.totalSteps,&stepOverrideApplied);
		if(!hasOnlySelectedSetup(generated,selected.name)) {
			QMessageBox::critical(this,"Case selection error","Generated source does not enable exactly the selected setup.");
			return;
		}
		const QString generatedDefinitions=generatedDefines(definesReference,selected);
		if(!hasExpectedLatticeMacros(generatedDefinitions,selected)) {
			QMessageBox::critical(this,"Case selection error","Generated definitions do not enable exactly one expected lattice model.");
			return;
		}
		if(!runSettings.totalSteps.isEmpty()&&!stepOverrideApplied) {
			QMessageBox::warning(this,"Unsupported setting","The selected case's step-count declaration was not found.");
			return;
		}
		QStringList stlFiles=selected.stlFiles;
		for(const QString& file: referencedStlFiles(generated,selected.name)) {
			if(!stlFiles.contains(file)) stlFiles.append(file);
		}
		QStringList missingStl;
		for(const QString& file:stlFiles) {
			if(!QFileInfo::exists(QDir::cleanPath(root+"/stl/"+file))) missingStl.append(file);
		}
		if(!missingStl.isEmpty()) {
			QMessageBox::warning(this,"Missing STL files",
				"Case \""+selected.name+"\" requires:\n"+missingStl.join('\n'));
			return;
		}
		if(!QDir::isAbsolutePath(runSettings.savePath)) runSettings.savePath=QDir::cleanPath(QDir(runSettings.savePath).absolutePath());
		if(!QDir().mkpath(runSettings.savePath)) {
			QMessageBox::critical(this,"Output directory error","Could not create output directory:\n"+runSettings.savePath);
			return;
		}
		// MSBuild creates MSBuildTemp* below TEMP. On systems where the user's %TEMP%
		// directory is not writable for the child process (or has restrictive ACLs),
		// the build fails with MSB1025 before compiling anything. Use a writable folder
		// inside the project's build tree for the configure/build child processes.
		const QString buildTemp=QDir::cleanPath(root+"/build/launcher-temp");
		if(!QDir().mkpath(buildTemp)) {
			QMessageBox::critical(this,"Build temp directory error","Could not create build temp directory:\n"+buildTemp);
			return;
		}
		QProcessEnvironment buildEnvironment=QProcessEnvironment::systemEnvironment();
		buildEnvironment.insert("TEMP",QDir::toNativeSeparators(buildTemp));
		buildEnvironment.insert("TMP",QDir::toNativeSeparators(buildTemp));
		buildEnvironment.insert("TMPDIR",QDir::toNativeSeparators(buildTemp));
		buildProcess.setProcessEnvironment(buildEnvironment);
		setupBackup=readFile(setupPath);
		definesBackup=readFile(definesPath);
		if(setupBackup.isEmpty()||definesBackup.isEmpty()) {
			QMessageBox::critical(this,"Source error","Could not read setup.cpp or defines.hpp.");
			return;
		}
		const QString backupDir=QDir::cleanPath(root+"/build/launcher-backup");
		if(QDir().mkpath(backupDir)) { // crash recovery in addition to the in-memory copy
			writeFile(backupDir+"/setup.cpp",setupBackup);
			writeFile(backupDir+"/defines.hpp",definesBackup);
		}
		if(!writeFile(setupPath,generated)||
		   !writeFile(definesPath,generatedDefinitions)) {
			writeFile(setupPath,setupBackup);
			writeFile(definesPath,definesBackup);
			QMessageBox::critical(this,"Source error","Could not write temporary source configuration.");
			return;
		}
		sourcesModified=true;
		setupWritten=generated;
		definesWritten=generatedDefinitions;
		totalStepsForRun=stepOverrideApplied?runSettings.totalSteps:QString();

		setBusy(true);
		buildPhase=BuildPhase::Configuring;
		output->clear();
		progress->setValue(0);
		currentTerminalLine.clear();
		pendingCarriageReturn=false;
		appendOutput("[Launcher] Selected: "+selected.name+"\n");
		appendOutput("[Launcher] Extensions: "+selected.macros.join(", ")+"\n");
		if(selected.macros.contains("INTERACTIVE_GRAPHICS")) {
			appendOutput("[Launcher] Interactive graphics: the simulation window starts paused; press P to start/pause, Esc to quit.\n");
		}
		if(!totalStepsForRun.isEmpty()) appendOutput("[Launcher] Total time steps: "+totalStepsForRun+"\n");
		appendOutput("[Launcher] VTK snapshots every "+QString::number(runSettings.saveInterval)+" steps to "+runSettings.savePath+"\n");
		appendOutput("[Launcher] Build temp: "+buildTemp+"\n");
		appendOutput("[Launcher] Building with CMake (Release)...\n");

		buildProcess.setWorkingDirectory(root);
		QStringList configureArgs={"-S",root,"-B",root+"/build","-DCMAKE_BUILD_TYPE=Release","-DFLUIDX3D_SMOKE_TEST=OFF"};
#ifdef Q_OS_LINUX
		// Cases rewrite defines.hpp; avoid stale X11 options in the CMake cache.
		configureArgs.append("-DFLUIDX3D_ENABLE_X11=AUTO");
#endif
		buildProcess.start("cmake",configureArgs);
	}

	void buildFinished(int exitCode, QProcess::ExitStatus status) {
		readBuildOutput();
		if(buildPhase==BuildPhase::Idle) return; // already handled (e.g. FailedToStart)
		if(status!=QProcess::NormalExit||exitCode!=0) {
			failBuild(buildPhase==BuildPhase::Configuring?QStringLiteral("CMake configure failed."):QStringLiteral("Build failed."));
			return;
		}
		if(buildPhase==BuildPhase::Configuring) {
			buildPhase=BuildPhase::Building;
			appendOutput("\n[Launcher] CMake configure succeeded. Building FluidX3D...\n");
			buildProcess.setWorkingDirectory(root);
			buildProcess.start("cmake",{"--build",root+"/build","--config","Release","--target","FluidX3D","--parallel"});
			return;
		}
		buildPhase=BuildPhase::Idle;
		appendOutput("\n[Launcher] Build succeeded. Starting FluidX3D...\n");
		QString exe;
#ifdef Q_OS_WIN
		const QString executableName="FluidX3D.exe";
#else
		const QString executableName="FluidX3D";
#endif
		const QStringList candidates={
			root+"/build/bin/Release/"+executableName,
			root+"/build/bin/"+executableName
		};
		for(const QString& candidate:candidates) {
			const QFileInfo file(candidate);
			if(file.isFile()&&file.isExecutable()) { exe=candidate; break; }
		}
		if(exe.isEmpty()) {
			failBuild(QStringLiteral("FluidX3D executable was not found after the build."));
			return;
		}
		appendOutput("[Launcher] Executable: "+exe+"\n");
		runProcess.setWorkingDirectory(QFileInfo(exe).absolutePath());
		QProcessEnvironment environment=QProcessEnvironment::systemEnvironment();
		environment.insert("FLUIDX3D_VTK_SAVE_INTERVAL",QString::number(runSettings.saveInterval));
		environment.insert("FLUIDX3D_VTK_SAVE_PATH",QDir::toNativeSeparators(runSettings.savePath));
		if(totalStepsForRun.isEmpty()) environment.remove("FLUIDX3D_TOTAL_STEPS");
		else environment.insert("FLUIDX3D_TOTAL_STEPS",totalStepsForRun);
		runProcess.setProcessEnvironment(environment);
		runProcess.start(exe,{});
	}

	void stop() {
		if(runProcess.state()!=QProcess::NotRunning) runProcess.kill();
		else if(buildProcess.state()!=QProcess::NotRunning) buildProcess.kill();
	}

	void runFinished(int exitCode, QProcess::ExitStatus status) {
		readRunOutput();
		if(status!=QProcess::NormalExit||exitCode!=0) {
			appendOutput("\n[Launcher] FluidX3D stopped or exited with code "+QString::number(exitCode)+".\n");
		}
		totalStepsForRun.clear();
		restoreSources();
		setBusy(false);
	}

	void closeEvent(QCloseEvent* event) override {
		if(runProcess.state()!=QProcess::NotRunning) {
			runProcess.kill();
			runProcess.waitForFinished(3000);
		}
		if(buildProcess.state()!=QProcess::NotRunning) {
			buildProcess.kill();
			buildProcess.waitForFinished(3000);
		}
		if(sourcesModified) restoreSources();
		event->accept();
	}
};

#include "main.moc"

int main(int argc,char** argv) {
	QApplication app(argc,argv);
	LauncherWindow window;
	window.show();
	return app.exec();
}
