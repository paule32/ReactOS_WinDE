"""Qt5 source audit viewer for ReactOS DE. Run: python tools/analyse.py"""
import sys
from pathlib import Path
try:
    from .source_audit import audit, render, reports, OPTIONS, ROOT
except ImportError:
    from source_audit import audit, render, reports, OPTIONS, ROOT
try:
    from PyQt5.QtCore import Qt, QThread, pyqtSignal
    from PyQt5.QtGui import QFont, QKeySequence
    from PyQt5.QtWidgets import (QApplication,QMainWindow,QPlainTextEdit,QDialog,QDialogButtonBox,
        QVBoxLayout,QGroupBox,QRadioButton,QButtonGroup,QAction,QMessageBox,QLabel)
except ImportError as exc:
    raise SystemExit('PyQt5 is required: python -m pip install PyQt5') from exc

LABELS={'All':'All categories','Active':'Active - selected build','Optional':'Optional - alternative builds','Test':'Test - regression and fixtures','Host Tool':'Host Tool - external utilities','Legacy':'Legacy - reference / compatibility','Unused':'Unused - confirmed redundant aliases','Unknown':'Unknown - needs manual review','Dependencies':'Dependencies - include/import graph'}
class CategoryDialog(QDialog):
    def __init__(self,parent=None):
        super().__init__(parent);self.setWindowTitle('Source Analysis - Category');self.setModal(True)
        layout=QVBoxLayout(self);layout.addWidget(QLabel('Select one analysis category:'))
        box=QGroupBox('Categories',self);items=QVBoxLayout(box);self.group=QButtonGroup(self);self.group.setExclusive(True)
        self.buttons={}
        for i,key in enumerate(OPTIONS):
            button=QRadioButton(LABELS[key],box);self.buttons[key]=button;self.group.addButton(button,i);items.addWidget(button)
        self.buttons['All'].setChecked(True);layout.addWidget(box)
        buttons=QDialogButtonBox(QDialogButtonBox.Ok|QDialogButtonBox.Cancel,self);buttons.accepted.connect(self.accept);buttons.rejected.connect(self.reject);layout.addWidget(buttons)
    def category(self):return OPTIONS[self.group.checkedId()]

class AnalysisWorker(QThread):
    result=pyqtSignal(str,str);failed=pyqtSignal(str)
    def __init__(self,root,category,parent=None):super().__init__(parent);self.root=root;self.category=category
    def run(self):
        try:
            data=audit(self.root,{'stage':30,'native':True});location=reports(self.root,data)
            self.result.emit(render(data,self.category),str(location))
        except Exception as exc:self.failed.emit(str(exc))

class MainWindow(QMainWindow):
    def __init__(self,root=ROOT):
        super().__init__();self.root=Path(root);self.worker=None;self.setWindowTitle('ReactOS DE - Source Analysis');self.resize(1000,700)
        self.editor=QPlainTextEdit(self);self.editor.setReadOnly(True);self.editor.setLineWrapMode(QPlainTextEdit.NoWrap);self.editor.setFont(QFont('Consolas',10));self.setCentralWidget(self.editor)
        self.editor.setPlainText('File -> New: select a source analysis category.\nAnalysis uses Stage 30 / native, without optional compression or USB flags.')
        file=self.menuBar().addMenu('&File');self.new_action=QAction('&New',self);self.new_action.setShortcut(QKeySequence.New);self.new_action.triggered.connect(self.new_analysis);file.addAction(self.new_action);file.addSeparator();exit_action=QAction('E&xit',self);exit_action.setShortcut(QKeySequence.Quit);exit_action.triggered.connect(self.close);file.addAction(exit_action)
        edit=self.menuBar().addMenu('&Edit');copy=QAction('&Copy',self);copy.setShortcut(QKeySequence.Copy);copy.triggered.connect(self.editor.copy);edit.addAction(copy);select=QAction('Select &All',self);select.setShortcut(QKeySequence.SelectAll);select.triggered.connect(self.editor.selectAll);edit.addAction(select)
        self.statusBar().showMessage('Ready')
    def new_analysis(self):
        dialog=CategoryDialog(self)
        if dialog.exec_()!=QDialog.Accepted:return
        self.new_action.setEnabled(False);self.statusBar().showMessage('Analysing ...')
        self.worker=AnalysisWorker(self.root,dialog.category(),self);self.worker.result.connect(self.show_result);self.worker.failed.connect(self.show_error);self.worker.finished.connect(self.finished);self.worker.start()
    def show_result(self,text,location):self.editor.setPlainText(text);self.statusBar().showMessage('Finished - reports: '+location)
    def show_error(self,message):self.statusBar().showMessage('Analysis failed');QMessageBox.critical(self,'Source analysis',message)
    def finished(self):self.new_action.setEnabled(True);self.worker.deleteLater();self.worker=None
    def closeEvent(self,event):
        if self.worker is not None and self.worker.isRunning():self.statusBar().showMessage('Analysis running; close after completion.');event.ignore()
        else:event.accept()

def main():
    app=QApplication(sys.argv);window=MainWindow();window.show();return app.exec_()
if __name__=='__main__':sys.exit(main())
