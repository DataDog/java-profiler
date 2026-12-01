---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-01 11:46:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 70 |
| Sample Rate | 1.17/sec |
| Health Score | 73% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 9 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 58-62 cores)</summary>

```
1796143265 60
1796143270 60
1796143275 60
1796143280 59
1796143285 59
1796143290 59
1796143295 59
1796143300 59
1796143305 59
1796143310 59
1796143315 59
1796143320 59
1796143325 59
1796143330 59
1796143335 59
1796143340 60
1796143345 60
1796143350 62
1796143355 62
1796143360 58
```
</details>

---

