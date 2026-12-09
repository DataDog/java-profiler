---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 05:34:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 75 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 11 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 69-75 cores)</summary>

```
1796812200 75
1796812205 75
1796812210 75
1796812215 75
1796812220 75
1796812225 75
1796812230 75
1796812235 75
1796812240 72
1796812245 72
1796812250 72
1796812255 72
1796812260 72
1796812265 72
1796812270 72
1796812275 72
1796812280 72
1796812285 72
1796812290 72
1796812295 72
```
</details>

---

