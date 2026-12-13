package ua.deyehub.shell

import android.Manifest
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Color
import android.net.Uri
import android.os.Bundle
import android.view.Gravity
import android.view.ViewGroup
import android.widget.Button
import android.widget.FrameLayout
import android.widget.TextView
import androidx.activity.ComponentActivity
import androidx.activity.result.contract.ActivityResultContracts
import androidx.camera.core.CameraSelector
import androidx.camera.core.ImageAnalysis
import androidx.camera.core.ImageProxy
import androidx.camera.core.Preview
import androidx.camera.lifecycle.ProcessCameraProvider
import androidx.camera.view.PreviewView
import androidx.core.content.ContextCompat
import com.google.mlkit.vision.barcode.BarcodeScanner
import com.google.mlkit.vision.barcode.BarcodeScannerOptions
import com.google.mlkit.vision.barcode.BarcodeScanning
import com.google.mlkit.vision.barcode.common.Barcode
import com.google.mlkit.vision.common.InputImage
import java.util.concurrent.Executors

/**
 * Scanner for the board QR code.
 * CameraX preview + bundled ML Kit barcode model (no Google Play services needed).
 * Also allows picking an already saved photo from the gallery.
 */
class QrScanActivity : ComponentActivity() {

    companion object {
        const val EXTRA_RESULT = "result"
        const val EXTRA_ERROR = "error"
    }

    private lateinit var preview: PreviewView
    private lateinit var hint: TextView
    private val analysis = Executors.newSingleThreadExecutor()
    private var scanner: BarcodeScanner? = null
    private var provider: ProcessCameraProvider? = null
    private var finished = false

    private val cameraPermission = registerForActivityResult(
        ActivityResultContracts.RequestPermission()
    ) { granted ->
        if (granted) startCamera()
        else fail("Немає дозволу на камеру. Дозволь камеру в налаштуваннях Android.")
    }

    private val galleryPicker = registerForActivityResult(
        ActivityResultContracts.GetContent()
    ) { uri ->
        if (uri != null) processPickedImage(uri)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val root = FrameLayout(this)
        root.setBackgroundColor(Color.BLACK)

        preview = PreviewView(this)
        root.addView(
            preview,
            FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT
            )
        )

        hint = TextView(this)
        hint.text = "Наведи камеру на QR-код плати"
        hint.setTextColor(Color.WHITE)
        hint.textSize = 16f
        val hintParams = FrameLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        )
        hintParams.gravity = Gravity.TOP or Gravity.CENTER_HORIZONTAL
        hintParams.topMargin = 96
        root.addView(hint, hintParams)

        val gallery = Button(this)
        gallery.text = "Вибрати фото з галереї"
        val galleryParams = FrameLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        )
        galleryParams.gravity = Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL
        galleryParams.bottomMargin = 160
        gallery.setOnClickListener { galleryPicker.launch("image/*") }
        root.addView(gallery, galleryParams)

        val close = Button(this)
        close.text = "Закрити"
        val closeParams = FrameLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        )
        closeParams.gravity = Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL
        closeParams.bottomMargin = 72
        close.setOnClickListener { finish() }
        root.addView(close, closeParams)

        setContentView(root)

        if (ContextCompat.checkSelfPermission(this, Manifest.permission.CAMERA) ==
            PackageManager.PERMISSION_GRANTED
        ) {
            preview.post { startCamera() }
        } else {
            preview.post { cameraPermission.launch(Manifest.permission.CAMERA) }
        }
    }

    private fun startCamera() {
        val future = ProcessCameraProvider.getInstance(this)
        future.addListener({
            try {
                val cameraProvider = future.get()
                provider = cameraProvider
                val previewUseCase = Preview.Builder().build()
                previewUseCase.setSurfaceProvider(preview.surfaceProvider)
                val analysisUseCase = ImageAnalysis.Builder()
                    .setBackpressureStrategy(ImageAnalysis.STRATEGY_KEEP_ONLY_LATEST)
                    .build()
                analysisUseCase.setAnalyzer(analysis) { proxy -> analyze(proxy) }
                cameraProvider.unbindAll()
                cameraProvider.bindToLifecycle(
                    this@QrScanActivity,
                    CameraSelector.DEFAULT_BACK_CAMERA,
                    previewUseCase,
                    analysisUseCase
                )
            } catch (e: Exception) {
                fail("Не вдалося відкрити камеру: " + (e.message ?: e.javaClass.simpleName))
            }
        }, ContextCompat.getMainExecutor(this))
    }

    private fun analyze(proxy: ImageProxy) {
        if (finished) {
            proxy.close()
            return
        }
        val media = proxy.image
        if (media == null) {
            proxy.close()
            return
        }
        val image = InputImage.fromMediaImage(media, proxy.imageInfo.rotationDegrees)
        var engine = scanner
        if (engine == null) {
            val options = BarcodeScannerOptions.Builder()
                .setBarcodeFormats(Barcode.FORMAT_QR_CODE)
                .build()
            engine = BarcodeScanning.getClient(options)
            scanner = engine
        }
        engine.process(image)
            .addOnSuccessListener { barcodes ->
                val raw = barcodes.firstOrNull { !it.rawValue.isNullOrBlank() }?.rawValue
                if (raw != null) ok(raw)
            }
            .addOnFailureListener { e ->
                // Keep scanning; surface only fatal errors.
            }
            .addOnCompleteListener { proxy.close() }
    }

    private fun processPickedImage(uri: Uri) {
        try {
            val image = InputImage.fromFilePath(this, uri)
            val options = BarcodeScannerOptions.Builder()
                .setBarcodeFormats(Barcode.FORMAT_QR_CODE)
                .build()
            val engine = BarcodeScanning.getClient(options)
            engine.process(image)
                .addOnSuccessListener { barcodes ->
                    val raw = barcodes.firstOrNull { !it.rawValue.isNullOrBlank() }?.rawValue
                    if (raw != null) ok(raw)
                    else fail("QR-код на фото не знайдено")
                }
                .addOnFailureListener { e ->
                    fail("Не вдалося розпізнати фото: " + (e.message ?: e.javaClass.simpleName))
                }
                .addOnCompleteListener { try { engine.close() } catch (e: Exception) { } }
        } catch (e: Exception) {
            fail("Не вдалося відкрити фото: " + (e.message ?: e.javaClass.simpleName))
        }
    }

    private fun ok(raw: String) {
        if (finished) return
        finished = true
        runOnUiThread {
            setResult(RESULT_OK, Intent().putExtra(EXTRA_RESULT, raw))
            finish()
        }
    }

    private fun fail(text: String) {
        if (finished) return
        finished = true
        runOnUiThread {
            setResult(RESULT_CANCELED, Intent().putExtra(EXTRA_ERROR, text))
            finish()
        }
    }

    override fun onDestroy() {
        finished = true
        try { provider?.unbindAll() } catch (e: Exception) { }
        try { scanner?.close() } catch (e: Exception) { }
        analysis.shutdownNow()
        super.onDestroy()
    }
}
