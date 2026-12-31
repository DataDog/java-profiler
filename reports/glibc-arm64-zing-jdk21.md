---
layout: default
title: glibc-arm64-zing-jdk21
---

## glibc-arm64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-31 07:14:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 20 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 151 |
| Sample Rate | 2.52/sec |
| Health Score | 158% |
| Threads | 9 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 46 |
| Sample Rate | 0.77/sec |
| Health Score | 48% |
| Threads | 10 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (2 unique values: 20-25 cores)</summary>

```
1798718935 20
1798718940 20
1798718945 20
1798718950 20
1798718955 20
1798718960 20
1798718965 20
1798718970 20
1798718975 25
1798718980 25
1798718985 25
1798718990 25
1798718995 25
1798719000 25
1798719005 25
1798719010 25
1798719015 25
1798719020 25
1798719025 25
1798719030 25
```
</details>

---

