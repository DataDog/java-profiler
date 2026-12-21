---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-21 11:29:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 76 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 2 |
| Sample Rate | 0.03/sec |
| Health Score | 2% |
| Threads | 2 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 65-76 cores)</summary>

```
1797870185 76
1797870190 76
1797870195 76
1797870200 76
1797870205 69
1797870210 69
1797870215 69
1797870220 69
1797870225 69
1797870230 69
1797870235 69
1797870240 69
1797870245 69
1797870250 69
1797870255 69
1797870260 65
1797870265 65
1797870270 65
1797870275 65
1797870280 65
```
</details>

---

