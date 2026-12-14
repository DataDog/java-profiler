---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 11:26:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 142 |
| Sample Rate | 2.37/sec |
| Health Score | 148% |
| Threads | 11 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 5 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 59-63 cores)</summary>

```
1797265158 60
1797265163 60
1797265168 60
1797265173 60
1797265178 60
1797265183 60
1797265188 60
1797265193 63
1797265198 63
1797265203 63
1797265208 63
1797265213 63
1797265218 59
1797265223 59
1797265228 59
1797265233 59
1797265238 59
1797265243 59
1797265248 59
1797265253 59
```
</details>

---

