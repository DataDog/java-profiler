---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 11:00:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 54-59 cores)</summary>

```
1797350150 59
1797350155 59
1797350160 59
1797350165 59
1797350170 59
1797350175 59
1797350180 59
1797350185 54
1797350190 54
1797350195 54
1797350200 54
1797350205 54
1797350210 54
1797350215 54
1797350220 54
1797350225 54
1797350230 54
1797350235 54
1797350240 54
1797350245 54
```
</details>

---

