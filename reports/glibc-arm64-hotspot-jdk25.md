---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:52:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 8 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 11 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1796644181 59
1796644186 59
1796644191 59
1796644196 59
1796644201 59
1796644206 59
1796644211 59
1796644216 64
1796644221 64
1796644226 59
1796644231 59
1796644236 59
1796644241 59
1796644246 59
1796644251 59
1796644256 59
1796644261 54
1796644266 54
1796644271 54
1796644276 54
```
</details>

---

