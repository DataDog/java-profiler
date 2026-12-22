---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-22 10:43:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 106 |
| Sample Rate | 1.77/sec |
| Health Score | 111% |
| Threads | 9 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (6 unique values: 30-58 cores)</summary>

```
1797953980 30
1797953985 32
1797953990 32
1797953995 32
1797954000 32
1797954005 32
1797954010 41
1797954015 41
1797954020 41
1797954025 41
1797954030 41
1797954035 41
1797954040 41
1797954045 41
1797954050 41
1797954055 41
1797954060 41
1797954065 41
1797954070 41
1797954075 41
```
</details>

---

