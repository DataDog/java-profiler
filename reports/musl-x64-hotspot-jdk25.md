---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 11:00:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 14 |
| CPU Cores (end) | 14 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 8 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 7 |
| Sample Rate | 0.12/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 14-23 cores)</summary>

```
1797350140 14
1797350145 14
1797350150 14
1797350155 14
1797350160 14
1797350165 14
1797350170 14
1797350175 14
1797350180 14
1797350185 14
1797350190 14
1797350195 14
1797350200 14
1797350205 14
1797350210 23
1797350215 23
1797350220 14
1797350225 14
1797350230 14
1797350235 14
```
</details>

---

