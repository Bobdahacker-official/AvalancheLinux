#pragma once
#include <ggml-backend.h>
#include <QtConcurrent>
#include <whisper.h>

// Keep the model resident while captions are visible. Only one chunk can be
// in flight, so a slow machine drops stale audio rather than falling behind.
class Captions final : public QWidget {
    QProcess audio;
    QByteArray samples;
    QFutureWatcher<QString> worker;
    using Model=std::shared_ptr<whisper_context>;
    Model model;
    QLabel *line = new QLabel("Listening to desktop audio…",this);
    void consume(){
        samples+=audio.readAllStandardOutput();
        constexpr int chunk=16000*4*2;
        if(samples.size()<chunk) return;
        if(worker.isRunning()){ samples=samples.right(chunk); return; }
        QByteArray data=samples.right(chunk);
        samples.clear();
        worker.setFuture(QtConcurrent::run([data,ctx=model](){
            std::vector<float> pcm(data.size()/2);
            float peak=0;
            for(size_t i=0;i<pcm.size();++i){
                pcm[i]=qFromLittleEndian<qint16>(data.constData()+2*i)/32768.f;
                peak=std::max(peak,std::abs(pcm[i]));
            }
            if(peak<0.005f) return QString();
            auto p=whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
            p.language="en";
            p.no_context=true;
            p.print_progress=p.print_realtime=p.print_timestamps=false;
            p.n_threads=qBound(1,QThread::idealThreadCount()-1,4);
            p.no_timestamps=true;
            if(whisper_full(ctx.get(),p,pcm.data(),int(pcm.size()))) return QString("Unable to transcribe audio");
            QString result;
            for(int i=0;i<whisper_full_n_segments(ctx.get());i++)
                result+=QString::fromUtf8(whisper_full_get_segment_text(ctx.get(),i));
            return result.trimmed();
        }));
    }
public:
    Captions(): QWidget(nullptr,Qt::Window|Qt::WindowStaysOnTopHint){
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle("Live captions in English");
        resize(770,138);
        auto box=new QVBoxLayout(this);
        line->setWordWrap(true);
        line->setTextFormat(Qt::PlainText);
        line->setAlignment(Qt::AlignCenter);
        line->setStyleSheet("background:#202024;color:white;font-size:22px;padding:18px;border:1px solid #484850;border-radius:10px");
        box->addWidget(line);
        ggml_backend_load_all();
        auto cfg=whisper_context_default_params();
        cfg.use_gpu=false;
        model=Model(whisper_init_from_file_with_params("/usr/share/avalanche/ggml-tiny.en.bin",cfg),whisper_free);
        if(!model){line->setText("Cannot open the English speech model.");return;}
        connect(&worker,&QFutureWatcher<QString>::finished,this,[this]{
            line->setText(worker.result().isEmpty()?"…":worker.result());
        });
        connect(&audio,&QProcess::readyReadStandardOutput,this,[this]{consume();});
        connect(&audio,&QProcess::finished,this,[this]{line->setText(audio.readAllStandardError());});
        audio.start("parec",{"--device=@DEFAULT_MONITOR@","--format=s16le","--rate=16000","--channels=1","--raw"});
    }
    ~Captions() override { audio.kill(); audio.waitForFinished(1000); }
};
