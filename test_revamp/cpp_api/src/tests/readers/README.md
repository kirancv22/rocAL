# readers — reader & decoder matrix

One suite per reader/decoder: load a small fixture dataset and assert the pipeline yields the
expected **sample count, shapes, dtypes and labels**.

**Maps legacy:** `external_source`, `multiple_dataloaders_test`, `dataloader`, `dataloader_tf`,
and the `python_api` reader demos (classification side moves to the Phase 2 pytest suite).

**Oracle:** structural / contract (count, shape, dtype, label), not a pixel oracle.

## Pending (one suite each)

- File / FolderReader, COCO, Caffe, Caffe2, CIFAR-10, TFRecord, MXNet RecordIO, NumPy,
  WebDataset, ExternalSource.
- Multiple-dataloader interleaving.
