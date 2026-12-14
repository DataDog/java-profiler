---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 15:49:21 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 11 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 54-59 cores)</summary>

```
1797281161 54
1797281166 54
1797281171 54
1797281176 54
1797281181 54
1797281186 54
1797281191 54
1797281196 54
1797281201 59
1797281206 59
1797281211 59
1797281216 59
1797281221 59
1797281226 59
1797281231 59
1797281236 59
1797281241 59
1797281246 59
1797281251 59
1797281256 59
```
</details>

---

